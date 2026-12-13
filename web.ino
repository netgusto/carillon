// ---------------------------------------------------------------------
// 9) WEB CONTROL: WiFi, the control page and its JSON API
// ---------------------------------------------------------------------
// The page (webpage.h) is served at http://carillon.local/ (or the board's address on the
// network) and asks /api/state for news once a second.
//
// Everything here runs on core 0 while loop() times the strikes alone on core 1: WiFi is
// started from the network task below (so its interrupt is on core 0), the HTTP server and
// the mDNS and DNS servers are pinned to core 0, and the build puts the WiFi event handler there
// (EventsCore=0, checked at the top of carillon.ino). The two sides only meet in commandQueue
// (page -> loop) and sharedStatus (loop -> page).
//
// Reading or writing flash pauses both cores, which would lengthen a pulse. WiFi touches flash
// when it starts (done in setup(), before any tune), when it saves a network and possibly when
// it changes mode (opening or closing the setup network): those wait for a gap between tunes,
// and hold the next tune back while they run (runFlashJobs()).
//
// WiFi: the board joins the network saved in its nvs partition. With none saved, or when the
// saved one has been out of reach for two minutes, it also opens its own open network
// "Carillon": join it with a phone and open http://192.168.4.1/ to choose a network and type
// its password. The new network is saved once the board has joined it, between tunes.

const char *const HOSTNAME = "carillon";
const char *const SETUP_NETWORK = "Carillon";
const unsigned long SETUP_AFTER_MS = 2UL * 60UL * 1000UL;   // saved network out of reach this long: open the setup network
const unsigned long SETUP_LINGER_MS = 3UL * 60UL * 1000UL;  // close it this long after joining a network
const unsigned long RETRY_SAVED_MS = 2UL * 60UL * 1000UL;   // while it is open, try the saved network again this often
const unsigned long JOIN_TIMEOUT_MS = 20000;
const unsigned long SCAN_MAX_AGE_MS = 15000;

httpd_handle_t httpServer = NULL;
DNSServer dnsServer;
volatile bool setupNetworkOpen = false;
SemaphoreHandle_t networkStarted = NULL;

// Work that may touch flash, done between tunes
enum FlashJob : uint8_t { JOB_NONE, JOB_SAVE_NETWORK, JOB_OPEN_SETUP, JOB_CLOSE_SETUP };
FlashJob flashJob = JOB_NONE;
unsigned long heldSince = 0;

enum JoinState : uint8_t { JOIN_IDLE, JOIN_TRYING, JOIN_OK, JOIN_FAILED };
volatile JoinState joinState = JOIN_IDLE;

// Shared by the HTTP server and the network task, under netMutex
SemaphoreHandle_t netMutex = NULL;
char typedSsid[33] = "";
char typedPass[65] = "";
bool networkTyped = false;
char joinSsid[33] = "";      // the network chosen on the setup page, for the page to show
String scanResults = "[]";   // networks heard, as JSON, for the setup page
bool scanWanted = false;
bool scanning = false;
unsigned long scanDoneMs = 0;

bool hasSavedNetwork() {
  wifi_config_t conf;
  return esp_wifi_get_config(WIFI_IF_STA, &conf) == ESP_OK && conf.sta.ssid[0] != 0;
}

// Text as a JSON string, quotes included
String jsonString(const char *s) {
  String out = "\"";
  for (; *s; s++) {
    char c = *s;
    if (c == '"' || c == '\\') {
      out += '\\';
      out += c;
    } else if ((uint8_t)c < 0x20) {
      char b[8];
      snprintf(b, sizeof b, "\\u%04x", c);
      out += b;
    } else {
      out += c;
    }
  }
  return out + "\"";
}

// Decode a form value (+ and %XX) in place
void urlDecode(char *s) {
  char *out = s;
  for (; *s; s++) {
    if (*s == '+') {
      *out++ = ' ';
    } else if (*s == '%' && isxdigit((uint8_t)s[1]) && isxdigit((uint8_t)s[2])) {
      char hex[3] = { s[1], s[2], 0 };
      *out++ = (char)strtol(hex, NULL, 16);
      s += 2;
    } else {
      *out++ = *s;
    }
  }
  *out = 0;
}

// ----- WiFi ------------------------------------------------------------

void openSetupNetwork() {
  // A station looking for a network that is not there keeps the radio hopping between
  // channels, and the phone on the setup network loses it: stop looking, retry from time to time.
  WiFi.setAutoReconnect(false);
  if (WiFi.status() != WL_CONNECTED) {
    WiFi.disconnect();
  }
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(SETUP_NETWORK);
  dnsServer.start(53, "*", WiFi.softAPIP());  // every name leads here, so phones show the page
  setupNetworkOpen = true;
  scanWanted = true;
}

void closeSetupNetwork() {
  dnsServer.stop();
  WiFi.softAPdisconnect(true);
  setupNetworkOpen = false;
  joinState = JOIN_IDLE;
}

// Save the network just joined (from memory, where WiFi.begin() put it, to flash).
void saveJoinedNetwork() {
  wifi_config_t conf;
  if (esp_wifi_get_config(WIFI_IF_STA, &conf) == ESP_OK) {
    esp_wifi_set_storage(WIFI_STORAGE_FLASH);
    esp_wifi_set_config(WIFI_IF_STA, &conf);
    esp_wifi_set_storage(WIFI_STORAGE_RAM);
  }
}

bool playerIdle() {
  bool idle;
  portENTER_CRITICAL(&statusMux);
  idle = sharedStatus.idle;
  portEXIT_CRITICAL(&statusMux);
  return idle;
}

// Run flashJob once the carillon is between tunes: hold the next tune back, give loop() 50 ms
// to finish a pass that may have just started one, and go ahead only if it is still idle.
// Returns the job done (a FlashJob, as int: Arduino declares functions before this enum), or JOB_NONE.
int runFlashJobs(unsigned long now) {
  if (flashJob == JOB_NONE) {
    return JOB_NONE;
  }
  if (!holdPlayback) {
    if (playerIdle()) {
      holdPlayback = true;
      heldSince = now;
    }
    return JOB_NONE;
  }
  if (now - heldSince < 50) {
    return JOB_NONE;
  }
  FlashJob done = JOB_NONE;
  if (playerIdle()) {
    done = flashJob;
    if (done == JOB_SAVE_NETWORK) {
      saveJoinedNetwork();
    } else if (done == JOB_OPEN_SETUP) {
      openSetupNetwork();
    } else if (done == JOB_CLOSE_SETUP) {
      closeSetupNetwork();
    }
    flashJob = JOB_NONE;
  }
  holdPlayback = false;  // if a tune slipped in, the job waits for its end
  return done;
}

void networkTask(void *) {
  // Start WiFi from here, on core 0. The saved network is read, but nothing is written back by
  // the way (mode changes, the setup network): saveJoinedNetwork() is the only writer.
  WiFi.persistent(false);
  WiFi.setHostname(HOSTNAME);
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);  // power saving delays answers by up to a third of a second
  // At full power (20 dBm) the router did not understand the board once 13 wires were plugged
  // into its header (2026-12-05): it heard the network at -60 dBm but could not join. At 8.5 dBm
  // it joins at once.
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
  bool savedNetwork = hasSavedNetwork();
  if (savedNetwork) {
    WiFi.begin();
  } else {
    openSetupNetwork();  // nothing to join: open the setup network now, before the first tune
  }
  startHttpServer();
  xSemaphoreGive(networkStarted);

  unsigned long offlineSince = millis(), onlineSince = 0, lastRetry = millis(), joinStarted = 0;
  bool wasOnline = false, mdnsStarted = false;
  wifi_config_t previous;  // the saved network, put back if a typed one cannot be joined
  memset(&previous, 0, sizeof previous);

  for (;;) {
    unsigned long now = millis();
    bool online = WiFi.status() == WL_CONNECTED;

    if (online && !wasOnline) {
      onlineSince = now;
      WiFi.setAutoReconnect(true);
      if (!mdnsStarted) {
        mdnsStarted = MDNS.begin(HOSTNAME);
        if (mdnsStarted) {
          MDNS.addService("http", "tcp", 80);
        }
      }
      if (joinState == JOIN_TRYING) {
        joinState = JOIN_OK;
        flashJob = JOB_SAVE_NETWORK;
      }
    }
    if (!online && wasOnline) {
      offlineSince = now;
    }
    wasOnline = online;

    if (flashJob == JOB_NONE && !setupNetworkOpen && !online && now - offlineSince > SETUP_AFTER_MS) {
      flashJob = JOB_OPEN_SETUP;
    }
    if (flashJob == JOB_OPEN_SETUP && online) {
      flashJob = JOB_NONE;  // back before it opened
    }
    if (runFlashJobs(now) == JOB_SAVE_NETWORK) {
      savedNetwork = true;
    }

    if (setupNetworkOpen) {
      dnsServer.processNextRequest();
      if (online && joinState != JOIN_TRYING && now - onlineSince > SETUP_LINGER_MS) {
        if (flashJob == JOB_NONE) {
          flashJob = JOB_CLOSE_SETUP;
        }
      } else if (!online && joinState != JOIN_TRYING && savedNetwork && now - lastRetry > RETRY_SAVED_MS) {
        WiFi.begin();
        lastRetry = now;
      }

      // Networks heard, for the setup page
      if (scanWanted && !scanning && joinState != JOIN_TRYING) {
        WiFi.scanNetworks(true);
        scanning = true;
        scanWanted = false;
      }
      if (scanning) {
        int n = WiFi.scanComplete();
        if (n >= 0 || n == WIFI_SCAN_FAILED) {
          String list = "[";
          int listed = 0;
          for (int i = 0; i < n; i++) {
            String name = WiFi.SSID(i);
            if (name.length() == 0) {
              continue;
            }
            bool strongerElsewhere = false;  // the same network heard from several points: keep the strongest
            for (int j = 0; j < n; j++) {
              if (j != i && WiFi.SSID(j) == name && (WiFi.RSSI(j) > WiFi.RSSI(i) || (WiFi.RSSI(j) == WiFi.RSSI(i) && j < i))) {
                strongerElsewhere = true;
                break;
              }
            }
            if (strongerElsewhere) {
              continue;
            }
            list += listed++ ? "," : "";
            list += "{\"ssid\":" + jsonString(name.c_str()) + ",\"rssi\":" + String(WiFi.RSSI(i)) +
                    ",\"open\":" + (WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? "true" : "false") + "}";
          }
          list += "]";
          WiFi.scanDelete();
          xSemaphoreTake(netMutex, portMAX_DELAY);
          scanResults = list;
          scanDoneMs = now;
          xSemaphoreGive(netMutex);
          scanning = false;
        }
      }
    }

    // A network chosen on the setup page. It is joined from memory only; saveJoinedNetwork()
    // saves it once the board is on it.
    if (networkTyped) {
      char ssid[33], pass[65];
      xSemaphoreTake(netMutex, portMAX_DELAY);
      memcpy(ssid, typedSsid, sizeof ssid);
      memcpy(pass, typedPass, sizeof pass);
      memset(typedPass, 0, sizeof typedPass);
      networkTyped = false;
      xSemaphoreGive(netMutex);
      esp_wifi_get_config(WIFI_IF_STA, &previous);
      WiFi.setAutoReconnect(false);
      WiFi.disconnect();
      WiFi.begin(ssid, pass[0] ? pass : NULL);
      memset(pass, 0, sizeof pass);
      joinState = JOIN_TRYING;
      joinStarted = now;
    }
    if (joinState == JOIN_TRYING && !online && now - joinStarted > JOIN_TIMEOUT_MS) {
      joinState = JOIN_FAILED;
      WiFi.disconnect();
      esp_wifi_set_config(WIFI_IF_STA, &previous);  // back to the saved network, in memory
    }

    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

// ----- HTTP ------------------------------------------------------------

esp_err_t sendJson(httpd_req_t *req, const String &body) {
  httpd_resp_set_type(req, "application/json");
  httpd_resp_set_hdr(req, "Cache-Control", "no-store");
  return httpd_resp_send(req, body.c_str(), body.length());
}

esp_err_t pageHandler(httpd_req_t *req) {
  httpd_resp_set_type(req, "text/html; charset=utf-8");
  httpd_resp_set_hdr(req, "Cache-Control", "no-store");
  return httpd_resp_send(req, PAGE_HTML, HTTPD_RESP_USE_STRLEN);
}

esp_err_t tunesHandler(httpd_req_t *req) {
  String s = "{\"titles\":[";
  for (int i = 0; i < SCORE_COUNT; i++) {
    s += (i ? "," : "") + jsonString(SCORE_TITLES[i]);
  }
  s += "],\"scaleTune\":" + String(TEST_SCALE) + ",\"scaleStepMs\":" + String(SCALE_STEP_MS) + ",\"durations\":[";
  for (int i = 0; i < SCORE_COUNT; i++) {
    s += (i ? "," : "") + String(scoreDurationMs[i]);
  }
  // The calibrated pulse of every bell at every level, in microseconds (before trim and light strength)
  s += "],\"trimMax\":" + String(TRIM_MAX) + ",\"pulses\":[";
  for (int lv = 0; lv < LEVEL_COUNT; lv++) {
    s += lv ? ",[" : "[";
    for (int b = 0; b < 13; b++) {
      s += (b ? "," : "") + String(calibration[lv].pulseUs[b]);
    }
    s += "]";
  }
  return sendJson(req, s + "]}");
}

esp_err_t stateHandler(httpd_req_t *req) {
  PlayerStatus st;
  portENTER_CRITICAL(&statusMux);
  st = sharedStatus;
  portEXIT_CRITICAL(&statusMux);
  unsigned long now = millis();

  unsigned long elapsed = st.tune >= 0 ? now - st.tuneStartMs : 0;
  if (elapsed > st.tuneDurationMs) {
    elapsed = st.tuneDurationMs;
  }
  long nextIn = (long)(st.nextSongMs - now);
  if (nextIn < 0) {
    nextIn = 0;
  }

  String s = "{\"tune\":" + String((int)st.tune) + ",\"elapsed\":" + String(elapsed) + ",\"duration\":" + String(st.tuneDurationMs);
  s += ",\"level\":" + String((int)st.level) + ",\"lightBoost\":" + String((int)st.lightBoostUs) + ",\"auto\":" + (st.autoPlay ? "true" : "false");
  s += ",\"interval\":" + String(st.intervalMs / 1000) + ",\"nextIn\":" + String(nextIn);
  s += ",\"trim\":[";  // tenths of a millisecond, per level and bell
  for (int lv = 0; lv < LEVEL_COUNT; lv++) {
    s += lv ? ",[" : "[";
    for (int b = 0; b < 13; b++) {
      s += (b ? "," : "") + String((int)st.trim[lv][b]);
    }
    s += "]";
  }
  s += "]";
  s += ",\"next\":" + String(st.deck[st.deckPos]) + ",\"pos\":" + String(st.deckPos) + ",\"deck\":[";
  for (int i = 0; i < SCORE_COUNT; i++) {
    s += (i ? "," : "") + String(st.deck[i]);
  }
  s += "],\"played\":" + String(st.playedCount);
  s += ",\"last\":{\"tune\":" + String((int)st.lastTune) + ",\"gapUs\":" + String(st.lastGapUs) + ",\"lateUs\":" + String(st.lastLateUs) + "}";
  // Live, read from loop()'s counters (single 32-bit words, so never torn)
  unsigned long gapNow = tuneMaxGapUs, lateNow = tuneMaxLateUs;
  s += ",\"timing\":{\"gapUs\":" + String(gapNow) + ",\"lateUs\":" + String(lateNow);
  s += ",\"worstGapUs\":" + String(max(worstGapUs, gapNow)) + ",\"worstLateUs\":" + String(max(worstLateUs, lateNow)) + "}";

  bool online = WiFi.status() == WL_CONNECTED;
  char ssid[33] = "";
  if (online) {
    wifi_ap_record_t ap;
    if (esp_wifi_sta_get_ap_info(&ap) == ESP_OK) {
      strlcpy(ssid, (const char *)ap.ssid, sizeof ssid);
    }
  }
  xSemaphoreTake(netMutex, portMAX_DELAY);
  String chosen = jsonString(joinSsid);
  xSemaphoreGive(netMutex);
  static const char *const JOIN_NAMES[] = { "idle", "trying", "ok", "failed" };
  s += ",\"wifi\":{\"online\":" + String(online ? "true" : "false") + ",\"ssid\":" + jsonString(ssid);
  s += ",\"ip\":\"" + (online ? WiFi.localIP().toString() : String("")) + "\",\"rssi\":" + String(online ? WiFi.RSSI() : 0);
  s += ",\"setup\":" + String(setupNetworkOpen ? "true" : "false") + ",\"setupName\":" + jsonString(SETUP_NETWORK);
  s += ",\"join\":\"" + String(JOIN_NAMES[joinState]) + "\",\"joinSsid\":" + chosen + "}";
  s += ",\"uptime\":" + String(now / 1000) + ",\"build\":\"" __DATE__ " " __TIME__ "\"}";
  return sendJson(req, s);
}

// /api/play?tune=N, /api/stop, /api/next,
// /api/settings?auto=0|1&interval=SECONDS&level=0..2&lightBoost=US (one of LIGHT_OFFSETS_US, may be negative),
// /api/test/scale?level=0..2, /api/test/bell?bell=0..12&level=0..2,
// /api/trim?bell=0..12&level=0..2&v=TENTHS (-TRIM_MAX..TRIM_MAX, tenths of a millisecond),
// /api/trim?reset=1 (every trim back to 0, once they have been added to pulseUs in the code)
esp_err_t commandHandler(httpd_req_t *req) {
  char query[96] = "", value[16];
  httpd_req_get_url_query_str(req, query, sizeof query);
  int what = (int)(intptr_t)req->user_ctx;
  bool ok = true;
  if (what == CMD_PLAY) {
    ok = httpd_query_key_value(query, "tune", value, sizeof value) == ESP_OK && sendCommand(CMD_PLAY, atoi(value));
  } else if (what == CMD_STOP || what == CMD_NEXT) {
    ok = sendCommand((CommandType)what, 0);
  } else if (what == CMD_SCALE) {
    ok = httpd_query_key_value(query, "level", value, sizeof value) == ESP_OK && sendCommand(CMD_SCALE, atoi(value));
  } else if (what == CMD_BELL) {
    char level[8];
    ok = httpd_query_key_value(query, "bell", value, sizeof value) == ESP_OK &&
         httpd_query_key_value(query, "level", level, sizeof level) == ESP_OK &&
         sendCommand(CMD_BELL, atoi(value) + 16 * atoi(level));
  } else if (what == CMD_TRIM && httpd_query_key_value(query, "reset", value, sizeof value) == ESP_OK) {
    ok = sendCommand(CMD_TRIM, -1);
  } else if (what == CMD_TRIM) {
    char level[8], v[8];
    ok = httpd_query_key_value(query, "bell", value, sizeof value) == ESP_OK &&
         httpd_query_key_value(query, "level", level, sizeof level) == ESP_OK &&
         httpd_query_key_value(query, "v", v, sizeof v) == ESP_OK;
    int bell = atoi(value), lv = atoi(level), trim = atoi(v);
    ok = ok && bell >= 0 && bell < 13 && lv >= 0 && lv < LEVEL_COUNT && trim >= -TRIM_MAX && trim <= TRIM_MAX &&
         sendCommand(CMD_TRIM, bell + 16 * lv + 256 * (trim + TRIM_MAX));
  } else {
    if (httpd_query_key_value(query, "auto", value, sizeof value) == ESP_OK) {
      ok &= sendCommand(CMD_AUTO, atoi(value));
    }
    if (httpd_query_key_value(query, "interval", value, sizeof value) == ESP_OK) {
      ok &= sendCommand(CMD_INTERVAL, atoi(value));
    }
    if (httpd_query_key_value(query, "level", value, sizeof value) == ESP_OK) {
      ok &= sendCommand(CMD_LEVEL, atoi(value));
    }
    if (httpd_query_key_value(query, "lightBoost", value, sizeof value) == ESP_OK) {
      ok &= sendCommand(CMD_LIGHT_BOOST, atoi(value));
    }
  }
  if (!ok) {
    httpd_resp_set_status(req, "400 Bad Request");
  }
  return sendJson(req, ok ? "{\"ok\":true}" : "{\"ok\":false}");
}

esp_err_t scanHandler(httpd_req_t *req) {
  xSemaphoreTake(netMutex, portMAX_DELAY);
  if (setupNetworkOpen && !scanning && (scanDoneMs == 0 || millis() - scanDoneMs > SCAN_MAX_AGE_MS)) {
    scanWanted = true;
  }
  String s = "{\"scanning\":" + String(scanWanted || scanning ? "true" : "false") + ",\"networks\":" + scanResults + "}";
  xSemaphoreGive(netMutex);
  return sendJson(req, s);
}

// POST /api/join, form body ssid=...&pass=...
esp_err_t joinHandler(httpd_req_t *req) {
  char body[256];
  int len = 0;
  while (len < (int)req->content_len && len < (int)sizeof body - 1) {
    int r = httpd_req_recv(req, body + len, sizeof body - 1 - len);
    if (r <= 0) {
      break;
    }
    len += r;
  }
  body[len] = 0;
  char ssid[100] = "", pass[200] = "";
  httpd_query_key_value(body, "ssid", ssid, sizeof ssid);
  httpd_query_key_value(body, "pass", pass, sizeof pass);
  memset(body, 0, sizeof body);
  urlDecode(ssid);
  urlDecode(pass);
  bool ok = setupNetworkOpen && ssid[0] && strlen(ssid) <= 32 && strlen(pass) <= 64;
  if (ok) {
    xSemaphoreTake(netMutex, portMAX_DELAY);
    strlcpy(typedSsid, ssid, sizeof typedSsid);
    strlcpy(typedPass, pass, sizeof typedPass);
    strlcpy(joinSsid, ssid, sizeof joinSsid);
    networkTyped = true;
    xSemaphoreGive(netMutex);
  }
  memset(pass, 0, sizeof pass);
  if (!ok) {
    httpd_resp_set_status(req, "400 Bad Request");
  }
  return sendJson(req, ok ? "{\"ok\":true}" : "{\"ok\":false}");
}

// Any other address: on the setup network, send phones to the page (that is how they notice
// it and offer to open it); otherwise, not found.
esp_err_t otherHandler(httpd_req_t *req) {
  if (setupNetworkOpen) {
    httpd_resp_set_status(req, "302 Found");
    httpd_resp_set_hdr(req, "Location", "http://192.168.4.1/");
    return httpd_resp_send(req, NULL, 0);
  }
  return httpd_resp_send_404(req);
}

void addRoute(const char *uri, httpd_method_t method, esp_err_t (*handler)(httpd_req_t *), int ctx = 0) {
  httpd_uri_t route = {};
  route.uri = uri;
  route.method = method;
  route.handler = handler;
  route.user_ctx = (void *)(intptr_t)ctx;
  httpd_register_uri_handler(httpServer, &route);
}

void startHttpServer() {
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  config.core_id = 0;
  config.stack_size = 8192;
  config.max_uri_handlers = 16;
  config.lru_purge_enable = true;  // a new visitor pushes out an idle connection instead of waiting
  config.uri_match_fn = httpd_uri_match_wildcard;
  if (httpd_start(&httpServer, &config) == ESP_OK) {
    addRoute("/", HTTP_GET, pageHandler);
    addRoute("/api/state", HTTP_GET, stateHandler);
    addRoute("/api/tunes", HTTP_GET, tunesHandler);
    addRoute("/api/play", HTTP_POST, commandHandler, CMD_PLAY);
    addRoute("/api/stop", HTTP_POST, commandHandler, CMD_STOP);
    addRoute("/api/next", HTTP_POST, commandHandler, CMD_NEXT);
    addRoute("/api/settings", HTTP_POST, commandHandler, CMD_AUTO);
    addRoute("/api/test/scale", HTTP_POST, commandHandler, CMD_SCALE);
    addRoute("/api/test/bell", HTTP_POST, commandHandler, CMD_BELL);
    addRoute("/api/trim", HTTP_POST, commandHandler, CMD_TRIM);
    addRoute("/api/scan", HTTP_GET, scanHandler);
    addRoute("/api/join", HTTP_POST, joinHandler);
    addRoute("/*", HTTP_GET, otherHandler);
  }
}

// Called once from setup(). Returns when WiFi has started (it reads and may write flash then),
// so that it is done before the first tune.
void startNetwork() {
  netMutex = xSemaphoreCreateMutex();
  networkStarted = xSemaphoreCreateBinary();
  xTaskCreatePinnedToCore(networkTask, "network", 6144, NULL, 1, NULL, 0);
  xSemaphoreTake(networkStarted, pdMS_TO_TICKS(10000));
}
