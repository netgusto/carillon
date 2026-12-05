
Score silent_night() {
    Score score;
    // Each nd.duration is in multiples of an eighth note.
    // e.g. 3.0 => 3 * (score.eighth_note_duration_seconds).
    score.eighth_note_duration_seconds = 3.0 / 8.0;
    score.melody = {
        // Phrase 1 & 2:
        {
            {
                {F4, 3.0}, {G4, 1.0}, {F4, 2.0}, {D4, 2.0}, {Rest, 5.0} // Voice 1
            },
//            {
//                {_A4, 3.0}, {AS4, 1.0}, {_A4, 2.0}, {F4, 2.0}, {Rest, 5.0} // Voice 2
//            }
        },
        {
            {
                {F4, 3.0}, {G4, 1.0}, {F4, 2.0}, {D4, 2.0}, {Rest, 5.0} // Voice 1
            },
//            {
//                {_A4, 3.0}, {AS4, 1.0}, {_A4, 2.0}, {F4, 2.0}, {Rest, 5.0} // Voice 2
//            }
        },
        // Phrase 3:
        {
            {
                {C5, 4.0}, {C5, 2.0}, {_A4, 2.0}, {Rest, 5.0} // Voice 1
            },
//            {
//                {G4, 4.0}, {G4, 2.0}, {E4, 2.0}, {Rest, 5.0} // Voice 2
//            }
        },
        // Phrase 4:
        {
            {
                {AS4, 4.0}, {AS4, 2.0}, {F4, 2.0}, {Rest, 5.0} // Voice 1
            },
//            {
//                {D4, 4.0}, {D4, 2.0}, {D4, 2.0}, {Rest, 5.0}   // Voice 2
//            }
        },
        // Phrase 5:
        {
            {
                {G4, 4.0}, {G4, 2.0}, {AS4, 3.0}, {_A4, 1.25}, {G4, 2.0},
                {F4, 3.0}, {G4, 1.0}, {F4, 2.25}, {D4, 2.0}, {Rest, 5.0} // Voice 1
            },
//            {
//                {D4, 4.0}, {D4, 2.0}, {F4, 3.0}, {E4, 1.25}, {D4, 2.0},
//                {C4, 3.0}, {D4, 1.0}, {C4, 2.25}, {F4, 2.0}, {Rest, 5.0} // Voice 2
//            }
        },
        // Phrase 6:
        {
            {
                {G4, 4.0}, {G4, 2.0}, {AS4, 3.0}, {_A4, 1.25}, {G4, 2.0},
                {F4, 3.0}, {G4, 1.0}, {F4, 2.25}, {D4, 2.0}, {Rest, 5.0} // Voice 1
            },
//            {
//                {D4, 4.0}, {D4, 2.0}, {F4, 3.0}, {E4, 1.25}, {D4, 2.0},
//                {C4, 3.0}, {D4, 1.0}, {C4, 2.25}, {F4, 2.0}, {Rest, 5.0} // Voice 2
//            }
        },
        // Phrase 7:
        {
            {
                {C5, 4.0}, {C5, 2.0}, {C5, 3.0}, {C5, 1.25}, {_A4, 2.0}, {AS4, 7.0}, {Rest, 5.0} // Voice 1
            },
//            {
//                {G4, 4.0}, {G4, 2.0}, {G4, 3.0}, {G4, 1.25}, {E4, 2.0}, {F4, 7.0}, {Rest, 5.0}   // Voice 2
//            }
        },
        // Phrase 8:
        {
            {
                {AS4, 3.0}, {F4, 1.0}, {D4, 2.0}, {F4, 2.0}, {G4, 1.75},
                {_A4, 1.75}, {AS4, 7.0}, {Rest, 2.0} // Voice 1
            },
//            {
//                {F4, 3.0}, {C4, 1.0}, {F4, 2.0}, {C4, 2.0}, {D4, 1.75},
//                {E4, 1.75}, {F4, 7.0}, {Rest, 2.0} // Voice 2
//            }
        }
    };

    return score;
}

Score pairsChromatic() {
    Score sc;
    // Each eighth note = 0.5 seconds -> 4.0 => 4 x 0.5 = 2 seconds per note
    sc.eighth_note_duration_seconds = 0.3;

    // Chromatic scale from C4 to B4
    std::vector<Note> chromatic = {
        C4, CS4, D4, DS4, E4, F4, FS4,
        G4, GS4, _A4, AS4, B4, C5
    };
    // We’ll form pairs (C4/C#4), (C#4/D4), (D4/D#4), etc.
    // That means we'll have (chromatic.size() - 1) measures total.
    int numPairs = chromatic.size() - 1; // e.g. 12 - 1 = 11

    for (int i = 0; i < numPairs; i++) {
        // Each measure has 2 voices
        std::vector<std::vector<NoteDuration>> measure(2);

        // Voice 0 = chromatic[i]
        measure[0].push_back({ chromatic[i], 2.0 });
        // Voice 1 = chromatic[i+1]
        measure[1].push_back({ chromatic[i + 1], 2.0 });

        // Store this measure in the score
        sc.melody.push_back(measure);
    }

    for (int i = 0; i < chromatic.size(); i++) {
        // Each measure has 2 voices
        std::vector<std::vector<NoteDuration>> measure(1);

        // Voice 0 = chromatic[i]
        measure[0].push_back({ chromatic[i], 2.0 });
        
        // Store this measure in the score
        sc.melody.push_back(measure);
    }

    return sc;
}

Score casse_noisette() {
    Score score;
    // Same eighth-note duration: 2.2 / 8.0
    score.eighth_note_duration_seconds = 2.2 / 8.0;

    // Build the melody as nested vectors: melody[measure][voice] = vector<NoteDuration>
    score.melody = {

        // measure 0
        {
            {
                {C5, 1.0}, {_A4, 1.0}, {C5, 2.0}, {B4, 2.0}, {GS4, 2.0}, {_A4, 2.0}
            }
        },

        // measure 1
        {
            {
                {GS4, 1.0}, {GS4, 1.0}, {GS4, 2.0}
            }
        },

        // measure 2
        {
            {
                {G4, 1.0}, {G4, 1.0}, {G4, 2.0}
            }
        },

        // measure 3
        {
            {
                {FS4, 1.0}, {FS4, 1.0}, {FS4, 2.0}
            }
        },

        // measure 4
        {
            {
                {E4, 1.0}, {_A4, 1.0}, {F4, 1.0}, {_A4, 1.0}, {E4, 2.0}
            }
        },

        // measure 5
        {
            {
                {C5, 0.45}, {B4, 0.5}, {_A4, 0.5}, {G4, 0.5}, {FS4, 2.0}
            }
        },



        // measure 6
        {
            {
                {F4, 1.0}, {D4, 1.0}, {F4, 2.0}, {E4, 2.0}, {C5, 2.0}, {B4, 2.0}
            }
        },

        // measure 7 (two voices in one measure)
        {
            {
                {C5, 1.0}, {C5, 1.0}, {C5, 2.0}
            },
//            {
//                {B4, 1.0}, {B4, 1.0}, {B4, 2.0}
//            }
        },

        // measure 8
        {
            {
                {B4, 1.0}, {B4, 1.0}, {B4, 2.0}
            }
        },

        // measure 9
        {
            {
                {_A4, 1.0}, {_A4, 1.0}, {GS4, 2.0}
            }
        },

        // measure 10
        {
            {
                {GS4, 1.0}, {B4, 1.0}, {_A4, 1.0}, {B4, 1.0}, {GS4, 2.0}
            }
        },

        // measure 11
        {
            {
                {C5, 0.45}, {B4, 0.5}, {_A4, 0.5}, {G4, 0.5}, {_A4, 5.0}
            }
        },
//
//
//
//        // measure 12
//        {
//            {
//                {C5, 1.0}, {_A4, 1.0}, {C5, 2.0}, {B4, 2.0}, {GS4, 2.0}, {_A4, 2.0}
//            }
//        },
//
//        // measure 13
//        {
//            {
//                {GS4, 1.0}, {GS4, 1.0}, {GS4, 2.0}
//            }
//        },
//
//        // measure 14
//        {
//            {
//                {G4, 1.0}, {G4, 1.0}, {G4, 2.0}
//            }
//        },
//
//        // measure 15
//        {
//            {
//                {FS4, 1.0}, {FS4, 1.0}, {FS4, 2.0}
//            }
//        },
//
//        // measure 16
//        {
//            {
//                {E4, 1.0}, {_A4, 1.0}, {F4, 1.0}, {_A4, 1.0}, {E4, 2.0}
//            }
//        },
//
//        // measure 17
//        {
//            {
//                {C5, 0.4}, {B4, 0.5}, {_A4, 0.5}, {G4, 0.5}, {FS4, 2.0}, {Rest, 4.0},
//            }
//        },
//
//        // measure 18
//        {
//            {
//                {C5, 0.4}, {B4, 0.5}, {_A4, 0.5}, {G4, 0.5}, {F4, 2.0}, {Rest, 4.0},
//            }
//        },
//
//        // measure 19
//        {
//            {
//                {C5, 0.5}, {B4, 0.5}, {_A4, 0.5}, {G4, 0.5}, {E4, 5.0}
//            }
//        }
    };

    return score;
}

Score last_christmas() {
    Score score;
    // Rhythm and notes checked against two transcriptions of the vocal line (durations in eighths).
    // Same eighth-note duration: 2.7 / 8.0
    score.eighth_note_duration_seconds = 2.7 / 8.0;

    // Build the melody as nested vectors: melody[measure][voice] = vector<NoteDuration>
    score.melody = {

        // measure 0: Last Christmas I gave you my heart
        {
            {
                {G4, 3.0}, {G4, 2.0}, {F4, 2.0}, {C4, 1.0}, {G4, 1.0}, {G4, 1.0}, {_A4, 1.0}, {F4, 3.0}
            }
        },

        // measure 1: but the very next day you gave it away
        {
            {
                {D4, 1.0}, {D4, 1.0}, {G4, 1.0}, {G4, 1.0}, {_A4, 2.0}, {F4, 3.0}, {F4, 1.0}, {E4, 1.0},
                {F4, 1.0}, {E4, 1.0}, {D4, 5.0}
            }
        },

        // measure 2: This year, to save me from tears
        {
            {
                {_A4, 3.0}, {G4, 4.0}, {D4, 1.0}, {_A4, 1.0}, {AS4, 1.0}, {_A4, 1.0}, {G4, 4.0}
            }
        },

        // measure 3: I'll give it to someone special
        {
            {
                {F4, 1.0}, {E4, 1.0}, {F4, 1.0}, {E4, 1.0}, {E4, 2.0}, {F4, 2.0}, {E4, 2.0}, {C4, 4.0}
            }
        }
    };

    return score;
}

Score somewhere_in_my_memory() {
    Score score;
    // Same eighth-note duration as in the Rust code
    score.eighth_note_duration_seconds = 5.0 / 8.0;

    // Build the melody as nested vectors:
    // score.melody[measureIndex][voiceIndex] = vector<NoteDuration>
    score.melody = {
        // measure 0
        {
            {
                {G4, 1.2}, {E4, 1.2}, {G4, 1.2}, {E4, 1.2}, {C5, 2.4}, {G4, 2.9}
            }
        },

        // measure 1
        {
            {
                {_A4, 0.6}, {C5, 0.6}, {F4, 1.2}, {E4, 0.6}, {G4, 0.6},
                {C4, 1.2}, {E4, 2.4}, {D4, 2.7}
            }
        },

        // measure 2
        {
            {
                {G4, 1.2}, {E4, 1.2}, {G4, 1.2}, {E4, 1.2}, {C5, 2.4}, {G4, 3.5}
            }
        },

        // measure 3
        {
            {
                {_A4, 0.3}, {B4, 0.3}, {C5, 0.8}, {G4, 1.2}, {E4, 2.7}
            }
        },

        // measure 4
        {
            {
                {F4, 0.3}, {E4, 0.3}, {D4, 0.7}, {C4, 2.7}
            }
        }
    };

    return score;
}

Score vive_le_vent() {
    Score score;
    // Match the Rust code: 2.5 / 8.0
    score.eighth_note_duration_seconds = 2.5 / 8.0;

    // Build the melody: melody[measureIndex][voiceIndex] = vector<NoteDuration>
    score.melody = {

        // measure 0
        {
            {
                {E4, 1.0}, {E4, 1.0}, {E4, 2.0},
                {E4, 1.0}, {E4, 1.0}, {E4, 2.0}
            }
        },

        // measure 1
        {
            {
                {E4, 1.0}, {G4, 1.0}, {C4, 1.5}, {D4, 0.5}, {E4, 4.0}
            }
        },

        // measure 2
        {
            {
                {F4, 1.0}, {F4, 1.0}, {F4, 1.5}, {F4, 0.5},
                {F4, 1.0}, {E4, 1.0}, {E4, 1.0}, {E4, 0.5}, {E4, 0.5}
            }
        },

        // measure 3
        {
            {
                {E4, 1.0}, {D4, 1.0}, {D4, 1.0},
                {E4, 1.0}, {D4, 2.0}, {G4, 2.0}
            }
        },

        // measure 4
        {
            {
                {E4, 1.0}, {E4, 1.0}, {E4, 2.0},
                {E4, 1.0}, {E4, 1.0}, {E4, 2.0}
            }
        },

        // measure 5
        {
            {
                {E4, 1.0}, {G4, 1.0}, {C4, 1.5}, {D4, 0.5}, {E4, 4.0}
            }
        },

        // measure 6
        {
            {
                {F4, 1.0}, {F4, 1.0}, {F4, 1.5}, {F4, 0.5},
                {F4, 1.0}, {E4, 1.0}, {E4, 1.0}, {E4, 0.5}, {E4, 0.5}
            }
        },

        // measure 7
        {
            {
                {G4, 1.0}, {G4, 1.0}, {F4, 1.0}, {D4, 1.0}, {C4, 4.0}
            }
        }
    };

    return score;
}

Score we_wish() {
    Score score;
    // Matching the Rust code: 2.7 / 8.0
    score.eighth_note_duration_seconds = 2.7 / 8.0;

    // Build the melody: melody[measureIndex][voiceIndex] = vector<NoteDuration>
    score.melody = {

        // measure 0
        {
            {
                {D4, 1.4}, {G4, 1.4}, {G4, 0.8}, {_A4, 0.8},
                {G4, 0.8}, {FS4, 0.8}, {E4, 1.5}, {E4, 1.5}
            }
        },

        // measure 1
        {
            {
                {E4, 1.4}, {_A4, 1.4}, {_A4, 0.8}, {B4, 0.8},
                {_A4, 0.8}, {G4, 0.8}, {FS4, 1.5}, {D4, 1.5}
            }
        },

        // measure 2
        {
            {
                {D4, 1.4}, {B4, 1.4}, {B4, 0.8}, {C5, 0.8},
                {B4, 0.8}, {_A4, 0.8}, {G4, 1.5}, {E4, 1.5}
            }
        },

        // measure 3
        {
            {
                {D4, 0.8}, {D4, 0.8}, {E4, 1.5}, {_A4, 1.5},
                {FS4, 1.5}, {G4, 8.0}
            }
        },

        // measure 4
        {
            {
                {D4, 1.4}, {G4, 1.4}, {G4, 1.4}, {G4, 1.4},
                {FS4, 3.0}, {FS4, 1.4}, {G4, 1.4}, {FS4, 1.4},
                {E4, 1.4}, {D4, 3.0}
            }
        },

        // measure 5
        {
            {
                {_A4, 1.4}, {B4, 1.4}, {_A4, 1.4}, {G4, 1.4},
                {FS4, 1.4}, {E4, 2.5}
            }
        },

        // measure 6
        {
            {
                {D4, 0.8}, {D4, 0.8}, {E4, 1.5}, {_A4, 1.5},
                {FS4, 1.5}, {G4, 2.5}
            }
        }
    };

    return score;
}

Score rocking_around() {
    Score score;
    // Sung melody and shuffle rhythm checked against a transcription of the vocal line (durations in eighths).
    // eighth_note_duration_seconds = 2.15 / 8.0
    score.eighth_note_duration_seconds = 2.15 / 8.0;

    // Build the melody: melody[measureIndex][voiceIndex] = vector<NoteDuration>
    score.melody = {

        // measure 0: Rock-in' a-round the
        {
            {
                {F4, 1.33}, {F4, 0.67}, {F4, 2.0}, {G4, 2.0}, {G4, 2.0}
            }
        },

        // measure 1: Christ-mas tree at the
        {
            {
                {F4, 2.0}, {F4, 1.33}, {G4, 2.67}, {F4, 1.33}, {F4, 0.67}
            }
        },

        // measure 2: Christ-mas par-ty hop (this bar kept exactly as originally written)
        {
            {
                {_A4, 1.0}, {_A4, 1.0}, {G4, 2.0}, {F4, 1.0}, {DS4, 2.0}, {C4, 8.0}
            }
        },

        // measure 3: Mis-tle-toe hung where
        {
            {
                {G4, 1.33}, {G4, 0.67}, {G4, 2.0}, {_A4, 2.0}, {_A4, 2.0}
            }
        },

        // measure 4: you can see ev-'ry
        {
            {
                {G4, 2.0}, {G4, 1.33}, {_A4, 2.67}, {G4, 1.33}, {G4, 0.67}
            }
        },

        // measure 5: cou-ple tries to stop
        {
            {
                {F4, 2.0}, {FS4, 2.0}, {G4, 2.0}, {DS4, 2.0}, {D4, 8.0}
            }
        },

        // measure 6: Rock-in' a-round the
        {
            {
                {F4, 1.33}, {F4, 0.67}, {F4, 2.0}, {G4, 2.0}, {G4, 2.0}
            }
        },

        // measure 7: Christ-mas tree, have a
        {
            {
                {F4, 2.0}, {F4, 1.33}, {G4, 2.67}, {F4, 1.33}, {F4, 0.67}
            }
        },

        // measure 8: hap-py ho-li-day (this bar kept exactly as originally written)
        {
            {
                {_A4, 1.0}, {_A4, 1.0}, {G4, 2.0}, {F4, 1.0}, {DS4, 2.0}, {C4, 6.0}
            }
        },

        // measure 9: Ev-'ry-one danc-ing
        {
            {
                {G4, 1.33}, {G4, 0.67}, {G4, 2.0}, {_A4, 2.0}, {_A4, 2.0}
            }
        },

        // measure 10: mer-ri-ly in the
        {
            {
                {G4, 2.0}, {G4, 1.33}, {_A4, 2.67}, {G4, 1.33}, {G4, 0.67}
            }
        },

        // measure 11: new old-fash-ioned way (ending unchanged)
        {
            {
                {F4, 3.5}, {FS4, 3.5}, {G4, 3.5}, {_A4, 1.25}, {F4, 1.75}, {C5, 2.0}, {AS4, 6.0}
            }
        }
    };

    return score;
}


Score petit_papa_noel() {
    Score score;
    // Two verses: the first ends on G, the second resolves to F. Note lengths checked against a score (durations in eighths).
    // Matching the Rust code: 2.6 / 8.0
    score.eighth_note_duration_seconds = 2.6 / 8.0;

    // Build the melody: melody[measureIndex][voiceIndex] = vector<NoteDuration>
    score.melody = {

        // measure 0: Pe-tit pa-pa No-ël
        {
            {
                {C4, 2.0}, {F4, 2.0}, {F4, 2.0}, {F4, 2.0}, {G4, 2.0}, {F4, 6.0}
            }
        },

        // measure 1: quand tu des-cen-dras du ciel
        {
            {
                {F4, 1.0}, {G4, 1.0}, {_A4, 2.0}, {_A4, 2.0}, {_A4, 2.0}, {AS4, 2.0}, {_A4, 6.0}
            }
        },

        // measure 2: a-vec des jou-ets par mil-liers
        {
            {
                {G4, 2.0}, {F4, 3.0}, {F4, 1.0}, {F4, 1.0}, {F4, 1.0}, {E4, 1.0}, {D4, 1.0}, {C4, 6.0}
            }
        },

        // measure 3: n'ou-blie pas mon pe-tit sou-lier
        {
            {
                {C4, 1.0}, {C4, 1.0}, {F4, 4.0}, {F4, 1.0}, {F4, 1.0}, {G4, 1.0}, {G4, 1.0}, {G4, 6.0}
            }
        },

        // measure 4: Pe-tit pa-pa No-ël
        {
            {
                {C4, 2.0}, {F4, 2.0}, {F4, 2.0}, {F4, 2.0}, {G4, 2.0}, {F4, 6.0}
            }
        },

        // measure 5: quand tu des-cen-dras du ciel
        {
            {
                {F4, 1.0}, {G4, 1.0}, {_A4, 2.0}, {_A4, 2.0}, {_A4, 2.0}, {AS4, 2.0}, {_A4, 6.0}
            }
        },

        // measure 6: a-vec des jou-ets par mil-liers
        {
            {
                {G4, 2.0}, {F4, 3.0}, {F4, 1.0}, {F4, 1.0}, {F4, 1.0}, {E4, 1.0}, {D4, 1.0}, {C4, 6.0}
            }
        },

        // measure 7: n'ou-blie pas mon pe-tit sou-lier
        {
            {
                {C4, 1.0}, {C4, 1.0}, {F4, 4.0}, {F4, 1.0}, {F4, 1.0}, {G4, 1.0}, {G4, 1.0}, {F4, 6.0}
            }
        }
    };

    return score;
}

Score carol_of_the_bells() {
    Score score;
    // Carol of the Bells (Leontovych), transposed G minor -> F minor to fit C4..C5.
    // Voices 2-3 are harmony from the original choral texture: comment them out if the hardware struggles.
    // Matching the Rust code: 2.0 / 8.0
    score.eighth_note_duration_seconds = 2.0 / 8.0;

    score.melody = {

        // measure 0: Intro: ostinato alone (2 bars)
        {
            {  // Voice 1 (melody)
                {GS4, 2.2}, {G4, 0.8}, {GS4, 1.0}, {F4, 2.0}, {GS4, 2.2}, {G4, 0.8},
                {GS4, 1.0}, {F4, 2.0}
            }
        },

        // measure 1: Ostinato + descending line underneath
        {
            {  // Voice 1 (melody)
                {GS4, 2.2}, {G4, 0.8}, {GS4, 1.0}, {F4, 2.0}, {GS4, 2.2}, {G4, 0.8},
                {GS4, 1.0}, {F4, 2.0}, {GS4, 2.2}, {G4, 0.8}, {GS4, 1.0}, {F4, 2.0},
                {GS4, 2.2}, {G4, 0.8}, {GS4, 1.0}, {F4, 2.0}
            },
            {  // Voice 2
                {F4, 6.0}, {DS4, 6.0}, {CS4, 6.0}, {C4, 6.0}
            }
        },

        // measure 2: Motif a third higher, ostinato below (parallel thirds)
        {
            {  // Voice 1 (melody)
                {C5, 2.2}, {AS4, 0.8}, {C5, 1.0}, {GS4, 2.0}, {C5, 2.2}, {AS4, 0.8},
                {C5, 1.0}, {GS4, 2.0}, {C5, 2.2}, {AS4, 0.8}, {C5, 1.0}, {GS4, 2.0},
                {C5, 2.2}, {AS4, 0.8}, {C5, 1.0}, {GS4, 2.0}
            },
            {  // Voice 2
                {GS4, 2.2}, {G4, 0.8}, {GS4, 1.0}, {F4, 2.0}, {GS4, 2.2}, {G4, 0.8},
                {GS4, 1.0}, {F4, 2.0}, {GS4, 2.2}, {G4, 0.8}, {GS4, 1.0}, {F4, 2.0},
                {GS4, 2.2}, {G4, 0.8}, {GS4, 1.0}, {F4, 2.0}
            }
        },

        // measure 3: Climax: Db chord, thirds rising into C5, then sixths and fifths
        {
            {  // Voice 1 (melody)
                {GS4, 2.2}, {GS4, 0.8}, {GS4, 1.0}, {AS4, 1.0}, {C5, 1.0}, {C5, 2.2},
                {C5, 0.8}, {C5, 1.0}, {AS4, 1.0}, {GS4, 1.0}, {AS4, 2.2}, {AS4, 0.8},
                {AS4, 1.0}, {C5, 1.0}, {AS4, 1.0}, {F4, 2.2}, {F4, 0.8}, {F4, 1.0},
                {F4, 2.0}
            },
            {  // Voice 2
                {F4, 2.2}, {F4, 0.8}, {F4, 1.0}, {G4, 1.0}, {GS4, 1.0}, {GS4, 2.2},
                {G4, 0.8}, {GS4, 1.0}, {F4, 2.0}, {CS4, 2.2}, {CS4, 0.8}, {CS4, 1.0},
                {DS4, 1.0}, {CS4, 1.0}, {C4, 2.2}, {C4, 0.8}, {C4, 1.0}, {C4, 2.0}
            },
            {  // Voice 3
                {CS4, 4.0}, {DS4, 2.0}, {Rest, 18.0}
            }
        },

        // measure 4: Scale runs as quick flourishes
        {
            {  // Voice 1 (melody)
                {C4, 0.75}, {D4, 0.75}, {E4, 0.75}, {F4, 0.75}, {G4, 0.75}, {GS4, 0.75},
                {AS4, 1.0}, {C5, 1.0}, {AS4, 2.0}, {GS4, 2.0}, {C4, 0.75}, {D4, 0.75},
                {E4, 0.75}, {F4, 0.75}, {G4, 0.75}, {GS4, 0.75}, {AS4, 1.0}, {C5, 1.0},
                {AS4, 2.0}, {GS4, 2.0}
            },
            {  // Voice 2
                {Rest, 4.5}, {D4, 2.0}, {E4, 2.0}, {F4, 2.0}, {Rest, 4.5}, {D4, 2.0},
                {E4, 2.0}, {F4, 2.0}
            }
        },

        // measure 5: Ostinato returns with the descending line
        {
            {  // Voice 1 (melody)
                {GS4, 2.2}, {G4, 0.8}, {GS4, 1.0}, {F4, 2.0}, {GS4, 2.2}, {G4, 0.8},
                {GS4, 1.0}, {F4, 2.0}, {GS4, 2.2}, {G4, 0.8}, {GS4, 1.0}, {F4, 2.0},
                {GS4, 2.2}, {G4, 0.8}, {GS4, 1.0}, {F4, 2.0}
            },
            {  // Voice 2
                {F4, 6.0}, {DS4, 6.0}, {CS4, 6.0}, {C4, 6.0}
            }
        },

        // measure 6: Ending: held tonic, closing echo, rolled F minor chord (C4 -> F4 -> Ab4)
        {
            {  // Voice 1 (melody)
                {F4, 6.0}, {C5, 2.0}, {AS4, 1.0}, {C5, 1.15}, {F4, 6.0}
            },
            {  // Voice 2
                {C4, 6.0}, {Rest, 4.0}, {C4, 6.15}
            },
            {  // Voice 3
                {Rest, 10.3}, {GS4, 5.85}
            }
        }
    };

    return score;
}

Score edwigs_theme() {
    Score score;
    // Hedwig's Theme (John Williams), 3/8, durations in eighths. Original key E minor, here F minor.
    // 12 of 60 notes fall outside C4..C5: the high ones are played an octave down, the low B3 on the nearest low bell.
    // Voice 2: on the three-note descent at the climax, each note also rings with the bell a major sixth above.
    score.eighth_note_duration_seconds = 2.7 / 8.0;

    score.melody = {

        // measure 0: phrase 1
        {
            {
                {C4, 1.0}, {F4, 1.5}, {GS4, 0.5}, {G4, 1.0}, {F4, 2.0}, {C5, 1.0}, {AS4, 3.0}, {G4, 3.0},
                {F4, 1.5}, {GS4, 0.5}, {G4, 1.0}, {E4, 2.0}, {FS4, 1.0}, {C4, 5.0}
            }
        },

        // measure 1: phrase 2 (climbs to the top bell)
        {
            {
                {C4, 1.0}, {F4, 1.5}, {GS4, 0.5}, {G4, 1.0}, {F4, 2.0}, {C5, 1.0}, {DS4, 2.0}, {D4, 1.0},
                {CS4, 2.0}, {_A4, 1.0}, {CS4, 1.5}, {C5, 0.5}, {B4, 1.0}, {C4, 2.0}, {GS4, 1.0}, {F4, 5.0}
            },
            {  // Voice 2
                {Rest, 7.0}, {C5, 2.0}, {B4, 1.0}, {AS4, 2.0}, {Rest, 12.0}
            }
        },

        // measure 2: second part
        {
            {
                {GS4, 1.0}, {C5, 2.0}, {GS4, 1.0}, {C5, 2.0}, {GS4, 1.0}, {CS4, 2.0}, {C5, 1.0}, {B4, 2.0},
                {G4, 1.0}, {GS4, 1.5}, {C5, 0.5}, {B4, 1.0}, {D4, 2.0}, {C4, 1.0}, {C5, 5.0}
            }
        },

        // measure 3: second part, climbing again
        {
            {
                {GS4, 1.0}, {C5, 2.0}, {GS4, 1.0}, {C5, 2.0}, {GS4, 1.0}, {DS4, 2.0}, {D4, 1.0}, {CS4, 2.0},
                {_A4, 1.0}, {CS4, 1.5}, {C5, 0.5}, {B4, 1.0}, {C4, 2.0}, {GS4, 1.0}, {F4, 6.0}
            },
            {  // Voice 2
                {Rest, 7.0}, {C5, 2.0}, {B4, 1.0}, {AS4, 2.0}, {Rest, 13.0}
            }
        }
    };

    return score;
}

Score deck_the_halls() {
    Score score;
    // Deck the Halls. Original range is one semitone wider than the bells; here in D flat major.
    // Everything fits except the top note of 'fa la la' in line 3 (D flat 5): the tonic chord is struck there instead.
    // Notes checked against a reference melody. Lengths are shaped by hand like a performance (written values:
    // quarter = 2, eighth = 1): leaning dotted notes, slightly uneven runs, breaths at line ends, a slowing ending.
    score.eighth_note_duration_seconds = 1.8 / 8.0;

    score.melody = {

        // measure 0: Deck the halls with boughs of holly, fa la la la la, la la la la
        {
            {
                {GS4, 3.2}, {FS4, 0.8}, {F4, 2.0}, {DS4, 2.0}, {CS4, 2.0}, {DS4, 2.0}, {F4, 2.0}, {CS4, 2.3},
                {DS4, 1.1}, {F4, 0.9}, {FS4, 1.1}, {DS4, 0.9}, {F4, 3.2}, {DS4, 0.8}, {CS4, 2.1}, {C4, 2.2},
                {CS4, 4.6}
            }
        },

        // measure 1: 'Tis the season to be jolly, fa la la la la, la la la la
        {
            {
                {GS4, 3.2}, {FS4, 0.8}, {F4, 2.0}, {DS4, 2.0}, {CS4, 2.0}, {DS4, 2.0}, {F4, 2.0}, {CS4, 2.3},
                {DS4, 1.1}, {F4, 0.9}, {FS4, 1.1}, {DS4, 0.9}, {F4, 3.2}, {DS4, 0.8}, {CS4, 2.1}, {C4, 2.2},
                {CS4, 4.6}
            }
        },

        // measure 2: Don we now our gay apparel, fa la la, la la la, la la la
        {
            {
                {DS4, 3.2}, {F4, 0.8}, {FS4, 2.0}, {DS4, 2.2}, {F4, 3.2}, {FS4, 0.8}, {GS4, 2.0}, {DS4, 2.2},
                {F4, 1.05}, {G4, 0.95}, {GS4, 2.0}, {AS4, 1.0}, {C5, 0.9}, {CS4, 2.4}, {C5, 2.1}, {AS4, 2.2},
                {GS4, 4.8}
            },
            {  // Voice 2 (chord)
                {Rest, 22.3}, {F4, 2.4}, {Rest, 9.1}
            },
            {  // Voice 3 (chord)
                {Rest, 22.3}, {GS4, 2.4}, {Rest, 9.1}
            }
        },

        // measure 3: Troll the ancient Yuletide carol, fa la la la la, la la la la
        {
            {
                {GS4, 3.2}, {FS4, 0.8}, {F4, 2.0}, {DS4, 2.0}, {CS4, 2.0}, {DS4, 2.0}, {F4, 2.0}, {CS4, 2.3},
                {AS4, 1.1}, {AS4, 0.9}, {AS4, 1.1}, {AS4, 0.9}, {GS4, 3.3}, {FS4, 0.9}, {F4, 2.3}, {DS4, 2.8},
                {CS4, 8.0}
            }
        }
    };

    return score;
}

Score feliz_navidad() {
    Score score;
    // Feliz Navidad (Jose Feliciano): verse then chorus. Durations in eighths.
    // The melody spans exactly one octave, so in A flat major every note is real (original key D major).
    // Notes and rhythm taken from a transcription of the melody.
    score.eighth_note_duration_seconds = 1.7 / 8.0;

    score.melody = {

        // measure 0: Feliz Navidad
        {
            {
                {DS4, 1.0}, {GS4, 2.0}, {G4, 1.0}, {GS4, 1.0}, {F4, 11.0}
            }
        },

        // measure 1: Feliz Navidad
        {
            {
                {F4, 1.0}, {AS4, 2.0}, {GS4, 1.0}, {F4, 1.0}, {DS4, 11.0}
            }
        },

        // measure 2: Feliz Navidad, prospero ano y felicidad
        {
            {
                {DS4, 1.0}, {GS4, 2.0}, {G4, 1.0}, {GS4, 1.0}, {F4, 3.0}, {CS4, 1.0}, {DS4, 1.0}, {F4, 2.0},
                {DS4, 2.0}, {DS4, 2.0}, {DS4, 1.0}, {CS4, 2.0}, {CS4, 1.0}, {C4, 10.0}
            }
        },

        // measure 3: I wanna wish you a Merry Christmas
        {
            {
                {C5, 1.0}, {C5, 1.0}, {C5, 1.0}, {C5, 2.0}, {AS4, 1.0}, {GS4, 1.0}, {GS4, 2.0}, {F4, 1.0},
                {F4, 2.0}, {GS4, 4.0}
            }
        },

        // measure 4: I wanna wish you a Merry Christmas
        {
            {
                {AS4, 1.0}, {AS4, 1.0}, {AS4, 1.0}, {AS4, 2.0}, {GS4, 1.0}, {F4, 1.0}, {F4, 2.0}, {DS4, 1.0},
                {DS4, 2.0}, {DS4, 4.0}
            }
        },

        // measure 5: I wanna wish you a Merry Christmas
        {
            {
                {C5, 1.0}, {C5, 1.0}, {C5, 1.0}, {C5, 1.0}, {AS4, 1.0}, {AS4, 1.0}, {GS4, 1.0}, {GS4, 2.0},
                {F4, 1.0}, {F4, 2.0}, {GS4, 1.0}, {GS4, 1.0}, {GS4, 1.0}
            }
        },

        // measure 6: from the bottom of my heart
        {
            {
                {G4, 1.0}, {G4, 3.0}, {GS4, 1.0}, {AS4, 3.0}, {AS4, 3.0}, {GS4, 8.0}
            }
        }
    };

    return score;
}

Score canon_de_noel() {
    Score score;
    // Canon de Noel (A. et J.-M. Versini), single voice. Durations in eighths (quarter = 2).
    // Transcribed from a sung recording and a handwritten score; here in E flat major.
    // One note is below the bells: the low B flat on 'les' in the first line is played on C4.
    score.eighth_note_duration_seconds = 2.1 / 8.0;

    score.melody = {

        // measure 0: N, N, voici venir les rennes
        {
            {
                {DS4, 2.0}, {Rest, 2.0}, {DS4, 2.0}, {Rest, 1.5}, {DS4, 0.5}, {F4, 1.5}, {F4, 0.5}, {D4, 1.5},
                {C4, 0.5}, {DS4, 2.0}, {Rest, 2.0}
            }
        },

        // measure 1: O, O, nous aurons des cadeaux
        {
            {
                {G4, 2.0}, {Rest, 2.0}, {G4, 2.0}, {Rest, 1.5}, {G4, 0.5}, {GS4, 1.5}, {GS4, 0.5}, {F4, 1.5},
                {D4, 0.5}, {G4, 2.0}, {Rest, 2.0}
            }
        },

        // measure 2: E, E, les enfants sont joyeux
        {
            {
                {AS4, 2.0}, {Rest, 2.0}, {AS4, 2.0}, {Rest, 1.5}, {AS4, 0.5}, {C5, 1.5}, {C5, 0.5}, {AS4, 1.5},
                {GS4, 0.5}, {AS4, 2.0}, {Rest, 2.0}
            }
        },

        // measure 3: L, L, c'est le soir de Noel
        {
            {
                {G4, 2.0}, {Rest, 2.0}, {G4, 2.0}, {Rest, 1.5}, {G4, 0.5}, {GS4, 1.5}, {GS4, 0.5}, {F4, 1.5},
                {D4, 0.5}, {DS4, 2.0}, {Rest, 2.0}
            }
        },

        // measure 4: Noel, Noel, N, O, E, L
        {
            {
                {G4, 2.0}, {DS4, 2.0}, {G4, 2.0}, {DS4, 1.5}, {G4, 0.5}, {GS4, 2.0}, {F4, 2.0}, {DS4, 2.0},
                {Rest, 2.0}
            }
        },

        // measure 5: Noel, Noel, N, O, E, L
        {
            {
                {G4, 2.0}, {DS4, 2.0}, {G4, 2.0}, {DS4, 1.5}, {G4, 0.5}, {GS4, 2.0}, {F4, 2.0}, {DS4, 6.0}
            }
        }
    };

    return score;
}

Score mon_beau_sapin() {
    Score score;
    // Mon beau sapin (O Tannenbaum), 3/4, written quarter = 2. Here in F major.
    // One note is above the bells (the D5 of the middle section): the B flat chord is struck there instead.
    // The matching high note one line later (C5) gets the C major chord under it, so the first chord has a partner.
    // Lengths are shaped by hand like a performance: leaning dotted notes, a breath at phrase ends, a slowing ending.
    score.eighth_note_duration_seconds = 2.8 / 8.0;

    score.melody = {

        // measure 0: Mon beau sapin, roi des forets
        {
            {
                {C4, 2.0}, {F4, 1.5}, {F4, 0.5}, {F4, 3.2}, {G4, 0.8}, {_A4, 1.5}, {_A4, 0.5}, {_A4, 3.4}
            }
        },

        // measure 1: que j'aime ta verdure
        {
            {
                {_A4, 1.0}, {G4, 1.0}, {_A4, 1.0}, {AS4, 2.0}, {E4, 2.0}, {G4, 2.12}, {F4, 3.4}
            }
        },

        // measure 2: Quand par l'hiver, bois et guerets
        {
            {
                {C5, 1.0}, {C5, 1.0}, {_A4, 1.0}, {D4, 3.2}, {C5, 0.8}, {C5, 1.0}, {AS4, 1.06}, {AS4, 3.4}
            },
            {  // Voice 2 (chord)
                {Rest, 3.0}, {F4, 3.2}, {Rest, 6.26}
            },
            {  // Voice 3 (chord)
                {Rest, 3.0}, {AS4, 3.2}, {Rest, 6.26}
            }
        },

        // measure 3: sont depouilles de leurs attraits
        {
            {
                {AS4, 1.0}, {AS4, 1.0}, {G4, 1.0}, {C5, 3.2}, {AS4, 0.8}, {AS4, 1.0}, {_A4, 1.06}, {_A4, 3.4}
            },
            {  // Voice 2 (chord)
                {Rest, 3.0}, {E4, 3.2}, {Rest, 6.26}
            },
            {  // Voice 3 (chord)
                {Rest, 3.0}, {G4, 3.2}, {Rest, 6.26}
            }
        },

        // measure 4: Mon beau sapin, roi des forets
        {
            {
                {C4, 1.0}, {F4, 1.5}, {F4, 0.5}, {F4, 3.2}, {G4, 0.8}, {_A4, 1.5}, {_A4, 0.5}, {_A4, 3.4}
            }
        },

        // measure 5: tu gardes ta parure
        {
            {
                {_A4, 1.0}, {G4, 1.0}, {_A4, 1.0}, {AS4, 2.16}, {E4, 2.3}, {G4, 2.6}, {F4, 6.0}
            }
        }
    };

    return score;
}

Score joy_to_the_world() {
    Score score;
    // Joy to the World, written quarter = 2. The melody spans exactly one octave, so in C major every note is real.
    // Strict time: note lengths exactly as in the reference melody, so the beat stays steady.
    score.eighth_note_duration_seconds = 2.4 / 8.0;

    score.melody = {

        // measure 0: Joy to the world, the Lord is come
        {
            {
                {C5, 2.0}, {B4, 1.5}, {_A4, 0.5}, {G4, 3.0}, {F4, 1.0}, {E4, 2.0}, {D4, 2.0}, {C4, 3.0}
            }
        },

        // measure 1: let earth receive her King
        {
            {
                {G4, 1.0}, {_A4, 3.0}, {_A4, 1.0}, {B4, 3.0}, {B4, 1.0}, {C5, 3.0}
            }
        },

        // measure 2: let every heart prepare Him room
        {
            {
                {C5, 1.0}, {C5, 1.0}, {B4, 1.0}, {_A4, 1.0}, {G4, 1.0}, {G4, 1.5}, {F4, 0.5}, {E4, 1.0}
            }
        },

        // measure 3: and heaven and nature sing
        {
            {
                {C5, 1.0}, {C5, 1.0}, {B4, 1.0}, {_A4, 1.0}, {G4, 1.0}, {G4, 1.5}, {F4, 0.5}, {E4, 1.0}
            }
        },

        // measure 4: and heaven and nature sing
        {
            {
                {E4, 1.0}, {E4, 1.0}, {E4, 1.0}, {E4, 1.0}, {E4, 0.5}, {F4, 0.5}, {G4, 3.0}
            }
        },

        // measure 5: and heaven, and heaven and nature sing
        {
            {
                {F4, 0.5}, {E4, 0.5}, {D4, 1.0}, {D4, 1.0}, {D4, 1.0}, {D4, 0.5}, {E4, 0.5}, {F4, 3.0},
                {E4, 0.5}, {D4, 0.5}, {C4, 1.0}, {C5, 2.0}, {_A4, 1.0}, {G4, 1.5}, {F4, 0.5}, {E4, 1.0},
                {F4, 1.0}, {E4, 2.0}, {D4, 2.0}, {C4, 8.0}
            }
        }
    };

    return score;
}

// Not in the playlist since 2026-12-05 (taken out of scoreByIndex) because it sounds bad on the bells.
// Add it back there to play it again.
Score let_it_snow() {
    Score score;
    // Let It Snow, verse - bridge - verse, written quarter = 2, swung. F major.
    // D5 and E5 are above the bells: 'since we've' is played on the top bell (C5), and the whole first 'let it snow' an octave down.
    // Strict time: note lengths exactly as in the reference melody, so the beat stays steady.
    score.eighth_note_duration_seconds = 1.7 / 8.0;

    score.melody = {

        // measure 0: Oh the weather outside is frightful
        {
            {
                {C4, 1.0}, {C4, 1.0}, {C5, 1.0}, {C5, 1.0}, {AS4, 2.0}, {_A4, 2.0}, {G4, 2.0}, {F4, 2.0},
                {C4, 4.0}
            }
        },

        // measure 1: but the fire is so delightful
        {
            {
                {C4, 1.5}, {C4, 0.5}, {G4, 3.0}, {F4, 1.0}, {G4, 3.0}, {F4, 1.0}, {E4, 2.0}, {C4, 4.0}
            }
        },

        // measure 2: and since we've no place to go
        {
            {
                {D4, 2.0}, {C5, 1.0}, {C5, 1.0}, {C5, 2.0}, {AS4, 2.0}, {_A4, 2.0}, {G4, 6.0}
            }
        },

        // measure 3: let it snow, let it snow, let it snow
        {
            {
                {E4, 1.5}, {D4, 0.5}, {C4, 2.0}, {C5, 1.5}, {AS4, 0.5}, {_A4, 2.0}, {_A4, 1.5}, {G4, 0.5},
                {F4, 6.0}
            }
        },

        // measure 4: When we finally kiss goodnight
        {
            {
                {E4, 1.5}, {F4, 0.5}, {G4, 1.5}, {_A4, 0.5}, {G4, 2.0}, {E4, 2.0}, {C5, 2.0}, {G4, 6.0}
            }
        },

        // measure 5: how I'll hate going out in the storm
        {
            {
                {E4, 1.5}, {G4, 0.5}, {F4, 2.0}, {F4, 1.5}, {E4, 0.5}, {D4, 2.0}, {C4, 1.5}, {D4, 0.5},
                {E4, 6.0}
            }
        },

        // measure 6: but if you really hold me tight
        {
            {
                {E4, 1.5}, {F4, 0.5}, {G4, 2.0}, {_A4, 1.5}, {G4, 0.5}, {E4, 2.0}, {C5, 2.0}, {G4, 8.0}
            }
        },

        // measure 7: all the way home I'll be warm
        {
            {
                {C5, 1.5}, {B4, 0.5}, {_A4, 2.0}, {B4, 2.0}, {G4, 1.5}, {B4, 0.5}, {C5, 6.0}
            }
        },

        // measure 8: Oh the weather outside is frightful
        {
            {
                {C4, 1.0}, {C4, 1.0}, {C5, 1.0}, {C5, 1.0}, {AS4, 2.0}, {_A4, 2.0}, {G4, 2.0}, {F4, 2.0},
                {C4, 4.0}
            }
        },

        // measure 9: but the fire is so delightful
        {
            {
                {C4, 1.5}, {C4, 0.5}, {G4, 3.0}, {F4, 1.0}, {G4, 3.0}, {F4, 1.0}, {E4, 2.0}, {C4, 4.0}
            }
        },

        // measure 10: and since we've no place to go
        {
            {
                {D4, 2.0}, {C5, 1.0}, {C5, 1.0}, {C5, 2.0}, {AS4, 2.0}, {_A4, 2.0}, {G4, 6.0}
            }
        },

        // measure 11: let it snow, let it snow, let it snow
        {
            {
                {E4, 1.5}, {D4, 0.5}, {C4, 2.0}, {C5, 1.5}, {AS4, 0.5}, {_A4, 2.0}, {_A4, 1.5}, {G4, 0.5},
                {F4, 8.0}
            }
        }
    };

    return score;
}

Score white_christmas() {
    Score score;
    // White Christmas, one chorus. One unit = one written quarter note. Here in C major.
    // The top note of the two runs (D5) is played as D4 with B4 above it; the low B before the final note is played as D4.
    // Lengths are shaped by hand like a performance: leaning dotted notes, a breath at phrase ends, a slowing ending.
    score.eighth_note_duration_seconds = 3.4 / 8.0;

    score.melody = {

        // measure 0: I'm dreaming of a white Christmas
        {
            {
                {E4, 4.0}, {F4, 1.0}, {E4, 1.0}, {DS4, 1.0}, {E4, 1.0}, {F4, 4.0}, {FS4, 1.0}, {G4, 4.3}
            }
        },

        // measure 1: just like the ones I used to know
        {
            {
                {_A4, 1.0}, {B4, 1.0}, {C5, 1.0}, {D4, 1.0}, {C5, 1.0}, {B4, 1.0}, {_A4, 1.0}, {G4, 6.3}
            },
            {  // Voice 2 (chord)
                {Rest, 3.0}, {B4, 1.0}, {Rest, 9.3}
            }
        },

        // measure 2: where the treetops glisten
        {
            {
                {C4, 1.0}, {D4, 1.0}, {E4, 2.0}, {E4, 2.0}, {E4, 1.0}, {_A4, 2.3}
            }
        },

        // measure 3: and children listen
        {
            {
                {G4, 1.0}, {C4, 2.0}, {C4, 2.0}, {C4, 1.0}, {G4, 2.3}
            }
        },

        // measure 4: to hear sleigh bells in the snow
        {
            {
                {F4, 1.0}, {E4, 4.0}, {F4, 1.0}, {E4, 1.0}, {D4, 1.0}, {C4, 1.0}, {D4, 8.3}
            }
        },

        // measure 5: I'm dreaming of a white Christmas
        {
            {
                {E4, 4.0}, {F4, 1.0}, {E4, 1.0}, {DS4, 1.0}, {E4, 1.0}, {F4, 4.0}, {FS4, 1.0}, {G4, 4.3}
            }
        },

        // measure 6: with every Christmas card I write
        {
            {
                {_A4, 1.0}, {B4, 1.0}, {C5, 1.0}, {D4, 1.0}, {C5, 1.0}, {B4, 1.0}, {_A4, 1.0}, {G4, 6.3}
            },
            {  // Voice 2 (chord)
                {Rest, 3.0}, {B4, 1.0}, {Rest, 9.3}
            }
        },

        // measure 7: may your days be merry and bright
        {
            {
                {C4, 1.0}, {D4, 1.0}, {E4, 2.0}, {E4, 2.0}, {E4, 1.0}, {_A4, 2.0}, {G4, 1.0}, {C5, 6.3}
            }
        },

        // measure 8: and may all your Christmases be white
        {
            {
                {C4, 1.0}, {D4, 1.0}, {E4, 2.0}, {E4, 2.0}, {_A4, 1.0}, {C4, 1.08}, {C4, 1.15}, {D4, 1.3},
                {C4, 8.0}
            }
        }
    };

    return score;
}

Score kling_glockchen() {
    Score score;
    // Kling, Gloeckchen, klingelingeling. 2/4, written quarter = 2. E flat major; every note is real.
    // Changes from the reference: the opening line is played twice, 'Kling,' is followed by a slightly longer pause each time,
    // and the last note of the song comes down to the home note.
    // Otherwise in strict time.
    score.eighth_note_duration_seconds = 3.1 / 8.0;

    score.melody = {

        // measure 0: Kling, Gloeckchen, klingelingeling, kling, Gloeckchen, kling
        {
            {
                {AS4, 2.38}, {G4, 1.0}, {GS4, 1.0}, {AS4, 0.5}, {C5, 0.5}, {AS4, 0.5}, {C5, 0.5}, {AS4, 2.0},
                {GS4, 2.0}, {F4, 1.0}, {AS4, 1.0}, {G4, 4.0}
            }
        },

        // measure 1: Kling, Gloeckchen, klingelingeling, kling, Gloeckchen, kling (again)
        {
            {
                {AS4, 2.38}, {G4, 1.0}, {GS4, 1.0}, {AS4, 0.5}, {C5, 0.5}, {AS4, 0.5}, {C5, 0.5}, {AS4, 2.0},
                {GS4, 2.0}, {F4, 1.0}, {AS4, 1.0}, {G4, 4.0}
            }
        },

        // measure 2: Lasst mich ein, ihr Kinder, ist so kalt der Winter
        {
            {
                {F4, 1.0}, {F4, 1.0}, {G4, 1.0}, {DS4, 1.0}, {G4, 2.0}, {F4, 2.0}, {GS4, 1.0}, {GS4, 1.0},
                {AS4, 1.0}, {F4, 1.0}, {GS4, 2.0}, {G4, 2.0}
            }
        },

        // measure 3: oeffnet mir die Tueren, lasst mich nicht erfrieren
        {
            {
                {F4, 1.0}, {F4, 1.0}, {G4, 1.0}, {_A4, 1.0}, {AS4, 2.0}, {F4, 2.0}, {G4, 1.0}, {C5, 1.0},
                {AS4, 1.0}, {_A4, 1.0}, {C5, 2.0}, {AS4, 2.0}
            }
        },

        // measure 4: Kling, Gloeckchen, klingelingeling, kling, Gloeckchen, kling
        {
            {
                {AS4, 2.38}, {G4, 1.0}, {GS4, 1.0}, {AS4, 0.5}, {C5, 0.5}, {AS4, 0.5}, {C5, 0.5}, {AS4, 2.0},
                {GS4, 2.0}, {F4, 1.0}, {AS4, 1.0}, {DS4, 6.0}
            }
        }
    };

    return score;
}

Score leise_rieselt() {
    Score score;
    // Leise rieselt der Schnee, one verse. Written quarter = 2. G major; every note is real.
    // Strict time: note lengths exactly as in the reference melody, so the beat stays steady.
    score.eighth_note_duration_seconds = 2.2 / 8.0;

    score.melody = {

        // measure 0: Leise rieselt der Schnee
        {
            {
                {B4, 4.0}, {B4, 2.0}, {_A4, 2.0}, {B4, 2.0}, {_A4, 2.0}, {G4, 12.0}
            }
        },

        // measure 1: still und starr ruht der See
        {
            {
                {G4, 4.0}, {E4, 2.0}, {G4, 2.0}, {FS4, 2.0}, {E4, 2.0}, {D4, 12.0}
            }
        },

        // measure 2: weihnachtlich glaenzet der Wald
        {
            {
                {_A4, 2.0}, {GS4, 2.0}, {_A4, 2.0}, {C5, 2.0}, {B4, 2.0}, {_A4, 2.0}, {G4, 12.0}
            }
        },

        // measure 3: freue dich, Christkind kommt bald
        {
            {
                {_A4, 3.0}, {E4, 1.0}, {E4, 2.0}, {FS4, 2.0}, {E4, 2.0}, {FS4, 2.0}, {G4, 12.0}
            }
        }
    };

    return score;
}

Score il_est_ne() {
    Score score;
    // Il est ne le divin enfant: refrain, verse, refrain. Written quarter = 2. F major.
    // The refrain is exact. The verse's top note (D5) is above the bells: the B flat chord is struck there instead.
    // Strict time: note lengths exactly as in the reference melody, so the beat stays steady.
    score.eighth_note_duration_seconds = 2.1 / 8.0;

    score.melody = {

        // measure 0: Il est ne le divin enfant, jouez hautbois, resonnez musettes
        {
            {
                {C4, 2.0}, {F4, 2.0}, {F4, 2.0}, {_A4, 1.0}, {F4, 1.0}, {C4, 2.0}, {F4, 2.0}, {F4, 4.0},
                {F4, 2.0}, {F4, 1.0}, {G4, 1.0}, {_A4, 2.0}, {AS4, 1.0}, {_A4, 1.0}, {G4, 2.0}, {F4, 2.0},
                {G4, 1.0}, {E4, 1.0}, {C4, 2.0}
            }
        },

        // measure 1: Il est ne le divin enfant, chantons tous son avenement
        {
            {
                {C4, 2.0}, {F4, 2.0}, {F4, 2.0}, {_A4, 1.0}, {F4, 1.0}, {C4, 2.0}, {F4, 2.0}, {F4, 4.0},
                {F4, 2.0}, {G4, 2.0}, {_A4, 2.0}, {AS4, 1.0}, {_A4, 1.0}, {G4, 2.0}, {C5, 2.0}, {F4, 4.0}
            }
        },

        // measure 2: Depuis plus de quatre mille ans, nous le promettaient les prophetes
        {
            {
                {_A4, 2.0}, {AS4, 2.0}, {C5, 2.0}, {AS4, 1.0}, {_A4, 1.0}, {AS4, 2.0}, {D4, 2.0}, {C5, 4.0},
                {_A4, 2.0}, {AS4, 2.0}, {C5, 2.0}, {D4, 1.0}, {C5, 1.0}, {AS4, 2.0}, {_A4, 2.0}, {_A4, 2.0},
                {G4, 2.0}
            },
            {  // Voice 2 (chord)
                {Rest, 10.0}, {F4, 2.0}, {Rest, 10.0}, {F4, 1.0}, {Rest, 9.0}
            },
            {  // Voice 3 (chord)
                {Rest, 10.0}, {AS4, 2.0}, {Rest, 10.0}, {AS4, 1.0}, {Rest, 9.0}
            }
        },

        // measure 3: depuis plus de quatre mille ans, nous attendions cet heureux temps
        {
            {
                {_A4, 2.0}, {AS4, 2.0}, {C5, 2.0}, {AS4, 1.0}, {_A4, 1.0}, {AS4, 2.0}, {D4, 2.0}, {C5, 4.0},
                {_A4, 2.0}, {AS4, 2.0}, {C5, 2.0}, {D4, 1.0}, {C5, 1.0}, {AS4, 2.0}, {_A4, 2.0}, {G4, 4.0}
            },
            {  // Voice 2 (chord)
                {Rest, 10.0}, {F4, 2.0}, {Rest, 10.0}, {F4, 1.0}, {Rest, 9.0}
            },
            {  // Voice 3 (chord)
                {Rest, 10.0}, {AS4, 2.0}, {Rest, 10.0}, {AS4, 1.0}, {Rest, 9.0}
            }
        },

        // measure 4: Il est ne le divin enfant, jouez hautbois, resonnez musettes
        {
            {
                {C4, 2.0}, {F4, 2.0}, {F4, 2.0}, {_A4, 1.0}, {F4, 1.0}, {C4, 2.0}, {F4, 2.0}, {F4, 4.0},
                {F4, 2.0}, {F4, 1.0}, {G4, 1.0}, {_A4, 2.0}, {AS4, 1.0}, {_A4, 1.0}, {G4, 2.0}, {F4, 2.0},
                {G4, 1.0}, {E4, 1.0}, {C4, 2.0}
            }
        },

        // measure 5: Il est ne le divin enfant, chantons tous son avenement
        {
            {
                {C4, 2.0}, {F4, 2.0}, {F4, 2.0}, {_A4, 1.0}, {F4, 1.0}, {C4, 2.0}, {F4, 2.0}, {F4, 4.0},
                {F4, 2.0}, {G4, 2.0}, {_A4, 2.0}, {AS4, 1.0}, {_A4, 1.0}, {G4, 2.0}, {C5, 2.0}, {F4, 8.0}
            }
        }
    };

    return score;
}

Score les_anges() {
    Score score;
    // Les anges dans nos campagnes: verse, then the Gloria twice. Written quarter = 2. E flat major.
    // One note is below the bells (the B flat on 'ex-' of 'in excelsis'): D4 is played instead.
    // Strict time: note lengths exactly as in the reference melody, so the beat stays steady.
    score.eighth_note_duration_seconds = 2.3 / 8.0;

    score.melody = {

        // measure 0: Les anges dans nos campagnes ont entonne l'hymne des cieux
        {
            {
                {G4, 2.0}, {G4, 2.0}, {G4, 2.0}, {AS4, 2.0}, {AS4, 3.0}, {GS4, 1.0}, {G4, 4.0}, {G4, 2.0},
                {F4, 2.0}, {G4, 2.0}, {AS4, 2.0}, {G4, 3.0}, {F4, 1.0}, {DS4, 4.0}
            }
        },

        // measure 1: et l'echo de nos montagnes redit ce chant melodieux
        {
            {
                {G4, 2.0}, {G4, 2.0}, {G4, 2.0}, {AS4, 2.0}, {AS4, 3.0}, {GS4, 1.0}, {G4, 4.0}, {G4, 2.0},
                {F4, 2.0}, {G4, 2.0}, {AS4, 2.0}, {G4, 3.0}, {F4, 1.0}, {DS4, 4.0}
            }
        },

        // measure 2: Gloria, in excelsis Deo
        {
            {
                {AS4, 4.0}, {C5, 1.0}, {AS4, 1.0}, {GS4, 1.0}, {G4, 1.0}, {GS4, 4.0}, {AS4, 1.0}, {GS4, 1.0},
                {G4, 1.0}, {F4, 1.0}, {G4, 4.0}, {GS4, 1.0}, {G4, 1.0}, {F4, 1.0}, {DS4, 1.0}, {F4, 3.0},
                {F4, 1.0}, {D4, 4.0}, {DS4, 2.0}, {F4, 2.0}, {G4, 2.0}, {GS4, 2.0}, {G4, 4.0}, {F4, 4.0}
            }
        },

        // measure 3: Gloria, in excelsis Deo
        {
            {
                {AS4, 4.0}, {C5, 1.0}, {AS4, 1.0}, {GS4, 1.0}, {G4, 1.0}, {GS4, 4.0}, {AS4, 1.0}, {GS4, 1.0},
                {G4, 1.0}, {F4, 1.0}, {G4, 4.0}, {GS4, 1.0}, {G4, 1.0}, {F4, 1.0}, {DS4, 1.0}, {F4, 3.0},
                {F4, 1.0}, {D4, 4.0}, {DS4, 2.0}, {F4, 2.0}, {G4, 2.0}, {GS4, 2.0}, {G4, 4.0}, {F4, 4.0},
                {DS4, 8.0}
            }
        }
    };

    return score;
}

Score minuit_chretiens() {
    Score score;
    // Minuit, chretiens: the verse, up to 'a cette nuit qui lui donne un Sauveur'. One unit = one eighth note; long-short pairs are 2:1.
    // C major; every note is real. It stops before the refrain ('Peuple a genoux'), which goes above the bells.
    // Strict time: note lengths exactly as in the reference melody, so the beat stays steady.
    score.eighth_note_duration_seconds = 3.4 / 8.0;

    score.melody = {

        // measure 0: Minuit, chretiens, c'est l'heure solennelle (same notes as line 3: the reference's own first bar is an odd variant)
        {
            {
                {E4, 2.0}, {E4, 1.33}, {E4, 0.67}, {G4, 3.33}, {G4, 0.67}, {_A4, 1.33}, {_A4, 0.67}, {F4, 1.33},
                {_A4, 0.67}, {C5, 4.0}
            }
        },

        // measure 1: ou l'homme Dieu descendit jusqu'a nous
        {
            {
                {G4, 1.33}, {G4, 0.67}, {E4, 1.33}, {D4, 0.67}, {C4, 1.33}, {C4, 0.67}, {E4, 1.33}, {F4, 0.67},
                {G4, 2.0}, {F4, 1.33}, {D4, 0.67}, {C4, 8.0}
            }
        },

        // measure 2: pour effacer la tache originelle
        {
            {
                {E4, 2.0}, {E4, 1.33}, {E4, 0.67}, {G4, 3.33}, {G4, 0.67}, {_A4, 1.33}, {_A4, 0.67}, {F4, 1.33},
                {_A4, 0.67}, {C5, 4.0}
            }
        },

        // measure 3: et de son Pere arreter le courroux
        {
            {
                {G4, 1.33}, {G4, 0.67}, {FS4, 1.33}, {E4, 0.67}, {B4, 2.0}, {G4, 1.33}, {_A4, 0.67}, {B4, 2.0},
                {C5, 1.33}, {B4, 0.67}, {E4, 7.33}
            }
        },

        // measure 4: Le monde entier tressaille d'esperance
        {
            {
                {G4, 0.67}, {G4, 2.0}, {_A4, 2.0}, {D4, 2.0}, {G4, 1.33}, {G4, 0.67}, {_A4, 1.33}, {G4, 0.67},
                {C5, 1.33}, {E4, 0.67}, {_A4, 2.0}
            }
        },

        // measure 5: a cette nuit qui lui donne un Sauveur
        {
            {
                {G4, 1.33}, {G4, 0.67}, {G4, 2.0}, {_A4, 2.0}, {D4, 2.0}, {G4, 1.33}, {G4, 0.67}, {_A4, 1.33},
                {G4, 0.67}, {C5, 1.33}, {E4, 0.67}, {G4, 10.0}
            }
        }
    };

    return score;
}

Score entre_le_boeuf() {
    Score score;
    // Entre le boeuf et l'ane gris. Written quarter = 2. C minor; the tune spans exactly one octave, every note is real.
    // Strict time: note lengths exactly as in the reference melody, so the beat stays steady.
    score.eighth_note_duration_seconds = 1.5 / 8.0;

    score.melody = {

        // measure 0: Entre le boeuf et l'ane gris
        {
            {
                {C4, 4.0}, {C4, 2.0}, {D4, 2.0}, {DS4, 4.0}, {C4, 4.0}, {G4, 4.0}, {G4, 4.0}, {G4, 8.0}
            }
        },

        // measure 1: dort, dort, dort le petit fils
        {
            {
                {C5, 8.0}, {G4, 8.0}, {G4, 2.0}, {F4, 2.0}, {DS4, 2.0}, {F4, 2.0}, {G4, 8.0}
            }
        },

        // measure 2: mille anges divins
        {
            {
                {C4, 2.0}, {D4, 2.0}, {DS4, 2.0}, {F4, 2.0}, {F4, 8.0}
            }
        },

        // measure 3: mille seraphins
        {
            {
                {G4, 2.0}, {F4, 2.0}, {DS4, 2.0}, {D4, 2.0}, {C4, 8.0}
            }
        },

        // measure 4: volent a l'entour de ce grand Dieu d'amour
        {
            {
                {C4, 2.0}, {D4, 2.0}, {DS4, 2.0}, {F4, 2.0}, {G4, 3.0}, {DS4, 1.0}, {F4, 2.0}, {G4, 2.0},
                {DS4, 4.0}, {D4, 4.0}, {C4, 12.0}
            }
        }
    };

    return score;
}

Score alle_jahre_wieder() {
    Score score;
    // Alle Jahre wieder, two verses. Written quarter = 2. C major; exactly one octave, every note is real.
    // Strict time: note lengths exactly as in the reference melody, so the beat stays steady.
    score.eighth_note_duration_seconds = 2.2 / 8.0;

    score.melody = {

        // measure 0: Alle Jahre wieder kommt das Christuskind
        {
            {
                {G4, 3.0}, {_A4, 1.0}, {G4, 2.0}, {F4, 2.0}, {E4, 4.0}, {D4, 4.0}, {C4, 2.0}, {D4, 1.0},
                {E4, 1.0}, {F4, 2.0}, {E4, 2.0}, {D4, 8.0}
            }
        },

        // measure 1: auf die Erde nieder, wo wir Menschen sind
        {
            {
                {E4, 2.0}, {G4, 2.0}, {_A4, 2.0}, {G4, 2.0}, {C5, 4.0}, {B4, 2.0}, {_A4, 2.0}, {G4, 2.0},
                {F4, 1.0}, {E4, 1.0}, {F4, 2.0}, {G4, 2.0}, {E4, 8.0}
            }
        },

        // measure 2: (second verse)
        {
            {
                {G4, 3.0}, {_A4, 1.0}, {G4, 2.0}, {F4, 2.0}, {E4, 4.0}, {D4, 4.0}, {C4, 2.0}, {D4, 1.0},
                {E4, 1.0}, {F4, 2.0}, {E4, 2.0}, {D4, 8.0}
            }
        },

        // measure 3: (second verse)
        {
            {
                {E4, 2.0}, {G4, 2.0}, {_A4, 2.0}, {G4, 2.0}, {C5, 4.0}, {B4, 2.0}, {_A4, 2.0}, {G4, 2.0},
                {F4, 1.0}, {E4, 1.0}, {F4, 2.0}, {G4, 2.0}, {E4, 12.0}
            }
        }
    };

    return score;
}

Score ihr_kinderlein_kommet() {
    Score score;
    // Ihr Kinderlein, kommet. Written quarter = 2. D flat major.
    // The ending steps down to the leading note and up to the home note (the reference repeats a note there instead).
    // One note is above the bells (the top of the last line): the D flat chord is struck there instead.
    // Strict time: note lengths exactly as in the reference melody, so the beat stays steady.
    score.eighth_note_duration_seconds = 1.7 / 8.0;

    score.melody = {

        // measure 0: Ihr Kinderlein, kommet, o kommet doch all
        {
            {
                {GS4, 2.0}, {GS4, 4.0}, {F4, 2.0}, {GS4, 2.0}, {GS4, 4.0}, {F4, 2.0}, {GS4, 2.0}, {FS4, 4.0},
                {DS4, 2.0}, {FS4, 2.0}, {F4, 6.0}
            }
        },

        // measure 1: zur Krippe her kommet in Bethlehems Stall
        {
            {
                {GS4, 2.0}, {GS4, 4.0}, {F4, 2.0}, {GS4, 2.0}, {GS4, 4.0}, {F4, 2.0}, {GS4, 2.0}, {FS4, 4.0},
                {DS4, 2.0}, {FS4, 2.0}, {F4, 6.0}
            }
        },

        // measure 2: und seht, was in dieser hochheiligen Nacht
        {
            {
                {F4, 2.0}, {DS4, 4.0}, {DS4, 2.0}, {DS4, 2.0}, {FS4, 4.0}, {FS4, 2.0}, {FS4, 2.0}, {F4, 4.0},
                {F4, 2.0}, {F4, 2.0}, {AS4, 6.0}
            }
        },

        // measure 3: der Vater im Himmel fuer Freude uns macht
        {
            {
                {AS4, 2.0}, {GS4, 4.0}, {GS4, 2.0}, {GS4, 2.0}, {CS4, 4.0}, {GS4, 2.0}, {F4, 2.0}, {FS4, 4.0},
                {DS4, 2.0}, {C4, 2.0}, {CS4, 10.0}
            },
            {  // Voice 2 (chord)
                {Rest, 10.0}, {F4, 4.0}, {Rest, 22.0}
            },
            {  // Voice 3 (chord)
                {Rest, 10.0}, {GS4, 4.0}, {Rest, 22.0}
            }
        }
    };

    return score;
}

Score o_du_froehliche() {
    Score score;
    // O du froehliche. Written quarter = 2. C major; exactly one octave, every note is real.
    // Strict time: note lengths exactly as in the reference melody, so the beat stays steady.
    score.eighth_note_duration_seconds = 2.0 / 8.0;

    score.melody = {

        // measure 0: O du froehliche, o du selige
        {
            {
                {G4, 4.0}, {_A4, 4.0}, {G4, 3.0}, {F4, 1.0}, {E4, 2.0}, {F4, 2.0}, {G4, 4.0}, {_A4, 4.0},
                {G4, 3.0}, {F4, 1.0}, {E4, 2.0}, {F4, 2.0}
            }
        },

        // measure 1: gnadenbringende Weihnachtszeit
        {
            {
                {G4, 4.0}, {G4, 4.0}, {_A4, 4.0}, {B4, 2.0}, {C5, 2.0}, {B4, 4.0}, {_A4, 4.0}, {G4, 8.0}
            }
        },

        // measure 2: Welt ging verloren, Christ ist geboren
        {
            {
                {D4, 3.0}, {E4, 1.0}, {D4, 2.0}, {E4, 2.0}, {F4, 3.0}, {G4, 1.0}, {F4, 4.0}, {E4, 3.0},
                {F4, 1.0}, {E4, 2.0}, {F4, 2.0}, {G4, 3.0}, {_A4, 1.0}, {G4, 4.0}
            }
        },

        // measure 3: freue, freue dich, o Christenheit
        {
            {
                {C5, 2.0}, {B4, 2.0}, {_A4, 2.0}, {G4, 2.0}, {C5, 2.0}, {_A4, 2.0}, {G4, 2.0}, {F4, 2.0},
                {E4, 4.0}, {D4, 4.0}, {C4, 12.0}
            }
        }
    };

    return score;
}

Score morgen_kommt_der_weihnachtsmann() {
    Score score;
    // Morgen kommt der Weihnachtsmann (the tune of 'Ah ! vous dirai-je, maman'). Written quarter = 2.
    // E flat major; every note is real.
    // Strict time: note lengths exactly as in the reference melody, so the beat stays steady.
    score.eighth_note_duration_seconds = 2.2 / 8.0;

    score.melody = {

        // measure 0: Morgen kommt der Weihnachtsmann, kommt mit seinen Gaben
        {
            {
                {DS4, 2.0}, {DS4, 2.0}, {AS4, 2.0}, {AS4, 2.0}, {C5, 2.0}, {C5, 2.0}, {AS4, 4.0}, {GS4, 2.0},
                {GS4, 2.0}, {G4, 2.0}, {G4, 2.0}, {F4, 2.0}, {F4, 2.0}, {DS4, 4.0}
            }
        },

        // measure 1: (middle lines)
        {
            {
                {AS4, 2.0}, {AS4, 2.0}, {GS4, 2.0}, {GS4, 2.0}, {G4, 2.0}, {G4, 2.0}, {G4, 2.0}, {F4, 2.0},
                {AS4, 2.0}, {AS4, 2.0}, {GS4, 2.0}, {GS4, 2.0}, {G4, 2.0}, {G4, 2.0}, {F4, 4.0}
            }
        },

        // measure 2: (first line again)
        {
            {
                {DS4, 2.0}, {DS4, 2.0}, {AS4, 2.0}, {AS4, 2.0}, {C5, 2.0}, {C5, 2.0}, {AS4, 4.0}, {GS4, 2.0},
                {GS4, 2.0}, {G4, 2.0}, {G4, 2.0}, {F4, 2.0}, {F4, 2.0}, {DS4, 10.0}
            }
        }
    };

    return score;
}

Score lasst_uns_froh() {
    Score score;
    // Lasst uns froh und munter sein, two verses. Written quarter = 2. C major; exactly one octave, every note is real.
    // Strict time: note lengths exactly as in the reference melody, so the beat stays steady.
    score.eighth_note_duration_seconds = 2.4 / 8.0;

    score.melody = {

        // measure 0: Lasst uns froh und munter sein und uns recht von Herzen freun
        {
            {
                {G4, 1.0}, {G4, 1.0}, {G4, 0.5}, {_A4, 0.5}, {G4, 0.5}, {F4, 0.5}, {E4, 1.0}, {E4, 1.0},
                {E4, 2.0}, {F4, 1.0}, {F4, 1.0}, {F4, 0.5}, {G4, 0.5}, {F4, 0.5}, {E4, 0.5}, {D4, 1.0},
                {D4, 1.0}, {D4, 2.0}
            }
        },

        // measure 1: Lustig, lustig, tralalalala, bald ist Nikolausabend da
        {
            {
                {C4, 1.0}, {D4, 1.0}, {E4, 1.0}, {F4, 1.0}, {G4, 0.5}, {_A4, 0.5}, {G4, 0.5}, {_A4, 0.5},
                {G4, 2.0}, {C5, 1.0}, {G4, 1.0}, {G4, 0.5}, {_A4, 0.5}, {G4, 0.5}, {F4, 0.5}, {E4, 1.0},
                {D4, 1.0}, {G4, 2.0}, {C5, 1.0}, {G4, 1.0}, {G4, 0.5}, {_A4, 0.5}, {G4, 0.5}, {F4, 0.5},
                {E4, 1.0}, {D4, 1.0}, {C4, 6.0}
            }
        },

        // measure 2: (second verse)
        {
            {
                {G4, 1.0}, {G4, 1.0}, {G4, 0.5}, {_A4, 0.5}, {G4, 0.5}, {F4, 0.5}, {E4, 1.0}, {E4, 1.0},
                {E4, 2.0}, {F4, 1.0}, {F4, 1.0}, {F4, 0.5}, {G4, 0.5}, {F4, 0.5}, {E4, 0.5}, {D4, 1.0},
                {D4, 1.0}, {D4, 2.0}
            }
        },

        // measure 3: (second verse)
        {
            {
                {C4, 1.0}, {D4, 1.0}, {E4, 1.0}, {F4, 1.0}, {G4, 0.5}, {_A4, 0.5}, {G4, 0.5}, {_A4, 0.5},
                {G4, 2.0}, {C5, 1.0}, {G4, 1.0}, {G4, 0.5}, {_A4, 0.5}, {G4, 0.5}, {F4, 0.5}, {E4, 1.0},
                {D4, 1.0}, {G4, 2.0}, {C5, 1.0}, {G4, 1.0}, {G4, 0.5}, {_A4, 0.5}, {G4, 0.5}, {F4, 0.5},
                {E4, 1.0}, {D4, 1.0}, {C4, 10.0}
            }
        }
    };

    return score;
}

Score rudolph() {
    Score score;
    // Rudolph the Red-Nosed Reindeer, the two verses. One unit = one eighth note. B flat major; every note is real.
    // Strict time: note lengths exactly as in the reference melody, so the beat stays steady.
    score.eighth_note_duration_seconds = 2.1 / 8.0;

    score.melody = {

        // measure 0: Rudolph the red-nosed reindeer
        {
            {
                {F4, 1.0}, {G4, 2.0}, {F4, 1.0}, {D4, 2.0}, {AS4, 2.0}, {G4, 2.0}, {F4, 6.0}
            }
        },

        // measure 1: had a very shiny nose
        {
            {
                {F4, 1.0}, {G4, 1.0}, {F4, 1.0}, {G4, 1.0}, {F4, 2.0}, {AS4, 2.0}, {_A4, 8.0}
            }
        },

        // measure 2: and if you ever saw it
        {
            {
                {DS4, 1.0}, {F4, 2.0}, {DS4, 1.0}, {C4, 2.0}, {_A4, 2.0}, {G4, 2.0}, {F4, 6.0}
            }
        },

        // measure 3: you would even say it glows
        {
            {
                {F4, 1.0}, {G4, 1.0}, {F4, 1.0}, {G4, 1.0}, {F4, 2.0}, {G4, 2.0}, {D4, 8.0}
            }
        },

        // measure 4: All of the other reindeer
        {
            {
                {F4, 1.0}, {G4, 2.0}, {F4, 1.0}, {D4, 2.0}, {AS4, 2.0}, {G4, 2.0}, {F4, 6.0}
            }
        },

        // measure 5: used to laugh and call him names
        {
            {
                {F4, 1.0}, {G4, 1.0}, {F4, 1.0}, {G4, 1.0}, {F4, 2.0}, {AS4, 2.0}, {_A4, 8.0}
            }
        },

        // measure 6: they never let poor Rudolph
        {
            {
                {DS4, 1.0}, {F4, 2.0}, {DS4, 1.0}, {C4, 2.0}, {_A4, 2.0}, {G4, 2.0}, {F4, 6.0}
            }
        },

        // measure 7: join in any reindeer games
        {
            {
                {F4, 1.0}, {G4, 1.0}, {F4, 1.0}, {G4, 1.0}, {F4, 2.0}, {C5, 2.0}, {AS4, 10.0}
            }
        }
    };

    return score;
}

Score jingle_bell_rock() {
    Score score;
    // Jingle Bell Rock, the verse twice (the bridge goes above the bells). One unit = one eighth note. C major.
    // 'be-gun' is sung on D sharp over an augmented chord; here it is played as a plain D.
    // Strict time: note lengths exactly as in the reference melody, so the beat stays steady.
    score.eighth_note_duration_seconds = 2.0 / 8.0;

    score.melody = {

        // measure 0: Jingle bell, jingle bell, jingle bell rock
        {
            {
                {C5, 1.0}, {C5, 1.0}, {C5, 2.0}, {B4, 1.0}, {B4, 1.0}, {B4, 2.0}, {_A4, 1.0}, {B4, 1.0},
                {_A4, 1.0}, {E4, 5.0}
            }
        },

        // measure 1: jingle bells swing and jingle bells ring
        {
            {
                {_A4, 1.0}, {B4, 1.0}, {_A4, 2.0}, {E4, 2.0}, {G4, 2.0}, {_A4, 1.0}, {B4, 1.0}, {_A4, 2.0},
                {F4, 4.0}
            }
        },

        // measure 2: snowing and blowing up bushels of fun
        {
            {
                {D4, 1.0}, {E4, 2.0}, {F4, 1.0}, {G4, 1.0}, {_A4, 2.0}, {G4, 1.0}, {D4, 1.0}, {E4, 1.0},
                {F4, 2.0}, {G4, 6.0}
            }
        },

        // measure 3: now the jingle hop has begun
        {
            {
                {_A4, 1.0}, {GS4, 1.0}, {_A4, 1.0}, {GS4, 1.0}, {_A4, 2.0}, {_A4, 2.0}, {D4, 1.0}, {D4, 5.0}
            }
        },

        // measure 4: Jingle bell, jingle bell, jingle bell rock
        {
            {
                {C5, 1.0}, {C5, 1.0}, {C5, 2.0}, {B4, 1.0}, {B4, 1.0}, {B4, 2.0}, {_A4, 1.0}, {B4, 1.0},
                {_A4, 1.0}, {E4, 5.0}
            }
        },

        // measure 5: jingle bells chime in jingle bell time
        {
            {
                {_A4, 1.0}, {B4, 1.0}, {_A4, 2.0}, {E4, 2.0}, {G4, 2.0}, {_A4, 1.0}, {B4, 1.0}, {_A4, 2.0},
                {F4, 4.0}
            }
        },

        // measure 6: dancing and prancing in Jingle Bell Square
        {
            {
                {D4, 1.0}, {E4, 2.0}, {F4, 1.0}, {G4, 1.0}, {_A4, 2.0}, {G4, 1.0}, {D4, 1.0}, {E4, 1.0},
                {F4, 2.0}, {G4, 6.0}
            }
        },

        // measure 7: in the frosty air
        {
            {
                {_A4, 1.0}, {_A4, 1.0}, {B4, 1.0}, {G4, 2.0}, {C5, 10.0}
            }
        }
    };

    return score;
}

Score santa_claus_is_coming() {
    Score score;
    // Santa Claus Is Coming to Town, the verse twice, swung. One unit = one eighth note. C major.
    // One note is below the bells: the low B on 'to' (in 'coming to town') is played as D4.
    // Strict time: note lengths exactly as in the reference melody, so the beat stays steady.
    score.eighth_note_duration_seconds = 1.75 / 8.0;

    score.melody = {

        // measure 0: You better watch out, you better not cry
        {
            {
                {G4, 2.0}, {E4, 1.33}, {F4, 0.67}, {G4, 2.0}, {G4, 3.33}, {G4, 0.67}, {_A4, 1.33}, {B4, 0.67},
                {C5, 2.0}, {C5, 4.0}
            }
        },

        // measure 1: better not pout, I'm telling you why
        {
            {
                {E4, 1.33}, {F4, 0.67}, {G4, 2.0}, {G4, 2.0}, {G4, 2.0}, {_A4, 1.33}, {G4, 0.67}, {F4, 2.0},
                {F4, 4.0}
            }
        },

        // measure 2: Santa Claus is coming to town
        {
            {
                {E4, 2.0}, {G4, 2.0}, {C4, 2.0}, {E4, 2.0}, {D4, 2.0}, {F4, 4.0}, {D4, 2.0}, {C4, 6.0}
            }
        },

        // measure 3: You better watch out, you better not cry
        {
            {
                {G4, 2.0}, {E4, 1.33}, {F4, 0.67}, {G4, 2.0}, {G4, 3.33}, {G4, 0.67}, {_A4, 1.33}, {B4, 0.67},
                {C5, 2.0}, {C5, 4.0}
            }
        },

        // measure 4: better not pout, I'm telling you why
        {
            {
                {E4, 1.33}, {F4, 0.67}, {G4, 2.0}, {G4, 2.0}, {G4, 2.0}, {_A4, 1.33}, {G4, 0.67}, {F4, 2.0},
                {F4, 4.0}
            }
        },

        // measure 5: Santa Claus is coming to town
        {
            {
                {E4, 2.0}, {G4, 2.0}, {C4, 2.0}, {E4, 2.0}, {D4, 2.0}, {F4, 4.0}, {D4, 2.0}, {C4, 10.0}
            }
        }
    };

    return score;
}

Score nutcracker_march() {
    Score score;
    // The Nutcracker, March (Tchaikovsky): the first theme, twice. One unit = one eighth note. G major.
    // The fanfare is an octave lower than usual so the answering phrase can start above it, as in the orchestra.
    // Two notes of the answer are above the bells (D5): the first becomes B4, the last D4.
    // Strict time: note lengths exactly as in the reference melody, so the beat stays steady.
    score.eighth_note_duration_seconds = 1.9 / 8.0;

    score.melody = {

        // measure 0: fanfare
        {
            {
                {D4, 2.0}, {D4, 0.67}, {D4, 0.67}, {D4, 0.66}, {E4, 2.0}, {E4, 2.0}, {FS4, 2.0}, {D4, 2.0},
                {E4, 4.0}, {D4, 2.0}, {D4, 0.67}, {D4, 0.67}, {D4, 0.66}, {E4, 2.0}, {E4, 2.0}, {FS4, 2.0},
                {D4, 2.0}, {E4, 3.5}
            }
        },

        // measure 1: answer
        {
            {
                {E4, 0.5}, {C5, 1.5}, {B4, 0.5}, {C5, 1.5}, {B4, 0.5}, {_A4, 1.5}, {G4, 0.5}, {FS4, 1.5},
                {D4, 0.5}, {B4, 1.5}, {C5, 0.5}, {B4, 1.5}, {_A4, 0.5}, {G4, 1.5}, {FS4, 0.5}, {E4, 1.5},
                {G4, 0.5}, {FS4, 1.5}, {E4, 0.5}, {DS4, 1.5}, {_A4, 0.5}, {G4, 1.5}, {FS4, 0.5}, {E4, 1.5},
                {B4, 0.5}, {C5, 1.5}, {B4, 0.5}, {_A4, 1.5}, {G4, 0.5}, {D4, 4.0}
            }
        },

        // measure 2: fanfare
        {
            {
                {D4, 2.0}, {D4, 0.67}, {D4, 0.67}, {D4, 0.66}, {E4, 2.0}, {E4, 2.0}, {FS4, 2.0}, {D4, 2.0},
                {E4, 4.0}, {D4, 2.0}, {D4, 0.67}, {D4, 0.67}, {D4, 0.66}, {E4, 2.0}, {E4, 2.0}, {FS4, 2.0},
                {D4, 2.0}, {E4, 3.5}
            }
        },

        // measure 3: answer
        {
            {
                {E4, 0.5}, {C5, 1.5}, {B4, 0.5}, {C5, 1.5}, {B4, 0.5}, {_A4, 1.5}, {G4, 0.5}, {FS4, 1.5},
                {D4, 0.5}, {B4, 1.5}, {C5, 0.5}, {B4, 1.5}, {_A4, 0.5}, {G4, 1.5}, {FS4, 0.5}, {E4, 1.5},
                {G4, 0.5}, {FS4, 1.5}, {E4, 0.5}, {DS4, 1.5}, {_A4, 0.5}, {G4, 1.5}, {FS4, 0.5}, {E4, 1.5},
                {B4, 0.5}, {C5, 1.5}, {B4, 0.5}, {_A4, 1.5}, {G4, 0.5}, {D4, 8.0}
            }
        }
    };

    return score;
}

Score frosty_the_snowman() {
    Score score;
    // Frosty the Snowman, two verses, swung. One unit = one eighth note. B flat major.
    // Every note is real except the very last one: the low B flat is below the bells, so the B flat chord is struck instead.
    // Strict time: note lengths exactly as in the reference melody, so the beat stays steady.
    score.eighth_note_duration_seconds = 1.7 / 8.0;

    score.melody = {

        // measure 0: Frosty the snowman was a jolly happy soul
        {
            {
                {F4, 4.0}, {D4, 3.33}, {DS4, 0.67}, {F4, 2.0}, {AS4, 4.0}, {_A4, 1.33}, {AS4, 0.67}, {C5, 2.0},
                {AS4, 2.0}, {_A4, 2.0}, {G4, 2.0}, {F4, 6.0}
            }
        },

        // measure 1: with a corncob pipe and a button nose and two eyes made out of coal
        {
            {
                {_A4, 1.33}, {AS4, 0.67}, {C5, 2.0}, {AS4, 2.0}, {_A4, 2.0}, {G4, 1.33}, {G4, 0.67}, {F4, 2.0},
                {AS4, 2.0}, {D4, 2.0}, {F4, 1.33}, {G4, 0.67}, {F4, 2.0}, {DS4, 2.0}, {D4, 2.0}, {C4, 2.0},
                {F4, 8.0}
            }
        },

        // measure 2: Frosty the snowman is a fairy tale they say
        {
            {
                {F4, 4.0}, {D4, 3.33}, {DS4, 0.67}, {F4, 2.0}, {AS4, 4.0}, {_A4, 1.33}, {AS4, 0.67}, {C5, 2.0},
                {AS4, 2.0}, {_A4, 2.0}, {G4, 2.0}, {F4, 6.0}
            }
        },

        // measure 3: he was made of snow but the children know how he came to life one day
        {
            {
                {_A4, 1.33}, {AS4, 0.67}, {C5, 2.0}, {AS4, 2.0}, {_A4, 2.0}, {G4, 1.33}, {G4, 0.67}, {F4, 2.0},
                {AS4, 2.0}, {D4, 2.0}, {F4, 1.33}, {G4, 0.67}, {F4, 2.0}, {DS4, 2.0}, {D4, 2.0}, {C4, 2.0},
                {D4, 10.0}
            },
            {  // Voice 2 (chord)
                {Rest, 26.0}, {F4, 10.0}
            },
            {  // Voice 3 (chord)
                {Rest, 26.0}, {AS4, 10.0}
            }
        }
    };

    return score;
}

Score suesser_die_glocken() {
    Score score;
    // Suesser die Glocken nie klingen. 6/8, one unit = one eighth note. C major; exactly one octave, every note is real.
    // Read from an engraved score.
    // Strict time: note lengths exactly as in the reference melody, so the beat stays steady.
    score.eighth_note_duration_seconds = 2.6 / 8.0;

    score.melody = {

        // measure 0: Suesser die Glocken nie klingen
        {
            {
                {E4, 1.5}, {E4, 0.5}, {E4, 1.0}, {E4, 1.0}, {D4, 1.0}, {E4, 1.0}, {G4, 3.0}, {D4, 3.0}
            }
        },

        // measure 1: als zu der Weihnachtszeit
        {
            {
                {D4, 1.5}, {D4, 0.5}, {D4, 1.0}, {D4, 1.0}, {C4, 1.0}, {D4, 1.0}, {E4, 6.0}
            }
        },

        // measure 2: 's ist, als ob Engelein singen
        {
            {
                {G4, 1.5}, {G4, 0.5}, {G4, 1.0}, {G4, 1.0}, {E4, 1.0}, {C4, 1.0}, {C5, 3.0}, {_A4, 3.0}
            }
        },

        // measure 3: wieder von Frieden und Freud
        {
            {
                {G4, 1.5}, {_A4, 0.5}, {G4, 1.0}, {G4, 1.0}, {F4, 1.0}, {D4, 1.0}, {C4, 6.0}
            }
        },

        // measure 4: wie sie gesungen in seliger Nacht
        {
            {
                {D4, 1.5}, {D4, 0.5}, {D4, 1.0}, {E4, 1.0}, {E4, 1.0}, {E4, 1.0}, {G4, 1.0}, {F4, 1.0},
                {D4, 1.0}, {E4, 3.0}
            }
        },

        // measure 5: wie sie gesungen in seliger Nacht
        {
            {
                {D4, 1.5}, {D4, 0.5}, {D4, 1.0}, {E4, 1.0}, {E4, 1.0}, {E4, 1.0}, {G4, 1.0}, {F4, 1.0},
                {D4, 1.0}, {E4, 3.0}
            }
        },

        // measure 6: Glocken mit heiligem Klang
        {
            {
                {G4, 1.5}, {F4, 0.5}, {E4, 1.0}, {E4, 1.0}, {D4, 1.0}, {C4, 1.0}, {C5, 3.0}, {_A4, 3.0}
            }
        },

        // measure 7: klinget die Erde entlang
        {
            {
                {G4, 1.5}, {_A4, 0.5}, {G4, 1.0}, {G4, 1.0}, {F4, 1.0}, {D4, 1.0}, {C4, 10.0}
            }
        }
    };

    return score;
}

Score vois_sur_ton_chemin() {
    Score score;
    // Vois sur ton chemin (Les Choristes): verse, chorus, verse, chorus. One unit = one eighth note.
    // D minor, as written; the tune spans only eight semitones, so every note is real. Read from a score of the soprano line.
    // Strict time: note lengths exactly as in the reference melody, so the beat stays steady.
    score.eighth_note_duration_seconds = 2.5 / 8.0;

    score.melody = {

        // measure 0: Vois sur ton chemin, gamins oublies, egares
        {
            {
                {_A4, 1.0}, {_A4, 1.0}, {_A4, 1.0}, {F4, 1.0}, {G4, 4.0}, {G4, 1.0}, {G4, 1.0}, {G4, 1.0},
                {E4, 1.0}, {F4, 1.0}, {F4, 1.0}, {G4, 1.0}, {_A4, 1.0}
            }
        },

        // measure 1: donne-leur la main pour les mener vers d'autres lendemains
        {
            {
                {F4, 1.0}, {F4, 1.0}, {F4, 1.0}, {D4, 1.0}, {E4, 1.0}, {G4, 1.0}, {F4, 1.0}, {E4, 1.0},
                {_A4, 1.0}, {F4, 1.0}, {E4, 1.0}, {D4, 1.0}, {E4, 2.0}, {CS4, 2.0}, {D4, 8.0}
            }
        },

        // measure 2: Sens au coeur de la nuit, l'onde d'espoir
        {
            {
                {D4, 3.0}, {D4, 1.0}, {G4, 2.5}, {F4, 0.5}, {E4, 1.0}, {F4, 5.0}, {G4, 1.0}, {F4, 1.0},
                {E4, 1.0}, {D4, 3.0}
            }
        },

        // measure 3: ardeur de la vie, sentier de gloire
        {
            {
                {D4, 1.0}, {G4, 2.5}, {F4, 0.5}, {E4, 1.0}, {_A4, 2.0}, {D4, 3.0}, {E4, 1.0}, {D4, 1.0},
                {CS4, 1.0}, {D4, 8.0}
            }
        },

        // measure 4: Bonheurs enfantins, trop vite oublies, effaces
        {
            {
                {_A4, 1.0}, {_A4, 1.0}, {_A4, 1.0}, {F4, 1.0}, {G4, 4.0}, {G4, 1.0}, {G4, 1.0}, {G4, 1.0},
                {E4, 1.0}, {F4, 1.0}, {F4, 1.0}, {G4, 1.0}, {_A4, 1.0}
            }
        },

        // measure 5: une lumiere doree brille sans fin tout au bout du chemin
        {
            {
                {F4, 1.0}, {F4, 1.0}, {F4, 1.0}, {D4, 1.0}, {E4, 1.0}, {G4, 1.0}, {F4, 1.0}, {E4, 1.0},
                {_A4, 1.0}, {F4, 1.0}, {E4, 1.0}, {D4, 1.0}, {E4, 2.0}, {CS4, 2.0}, {D4, 8.0}
            }
        },

        // measure 6: Sens au coeur de la nuit, l'onde d'espoir
        {
            {
                {D4, 3.0}, {D4, 1.0}, {G4, 2.5}, {F4, 0.5}, {E4, 1.0}, {F4, 5.0}, {G4, 1.0}, {F4, 1.0},
                {E4, 1.0}, {D4, 3.0}
            }
        },

        // measure 7: ardeur de la vie, sentier de gloire
        {
            {
                {D4, 1.0}, {G4, 2.5}, {F4, 0.5}, {E4, 1.0}, {_A4, 2.0}, {D4, 3.0}, {E4, 1.0}, {D4, 1.0},
                {CS4, 1.0}, {D4, 10.0}
            }
        }
    };

    return score;
}

Score nutcracker_reed_flutes() {
    Score score;
    // The Nutcracker, Dance of the Reed Flutes (Tchaikovsky): the main theme twice, then a short close. G major.
    // One unit = one sixteenth note. The original spans two and a half octaves with very fast flourishes, so this is a reduction:
    // the opening sits an octave closer to the peak, four-note flourishes become two notes, and octave leaps use the fifth instead.
    // Strict time: note lengths exactly as in the reference melody, so the beat stays steady.
    score.eighth_note_duration_seconds = 1.6 / 8.0;

    score.melody = {

        // measure 0: theme: the staccato opening, up to the high note
        {
            {
                {G4, 1.0}, {FS4, 1.0}, {G4, 1.0}, {FS4, 1.0}, {G4, 2.0}, {FS4, 2.0}, {_A4, 2.0}, {D4, 1.0},
                {G4, 1.0}, {B4, 4.0}
            }
        },

        // measure 1: the falling run and the held leading note
        {
            {
                {C5, 1.0}, {B4, 1.0}, {C5, 1.0}, {B4, 1.0}, {_A4, 1.0}, {G4, 1.0}, {D4, 2.0}, {G4, 4.0},
                {FS4, 4.0}
            }
        },

        // measure 2: answer
        {
            {
                {B4, 1.0}, {E4, 1.0}, {E4, 1.0}, {E4, 1.0}, {E4, 2.0}, {D4, 2.0}, {B4, 1.0}, {E4, 1.0},
                {E4, 1.0}, {E4, 1.0}, {E4, 2.0}, {D4, 2.0}
            }
        },

        // measure 3: and back round
        {
            {
                {B4, 1.0}, {G4, 1.0}, {G4, 1.0}, {G4, 1.0}, {G4, 1.0}, {FS4, 1.0}, {_A4, 1.0}, {G4, 1.0},
                {G4, 1.0}, {FS4, 1.0}, {E4, 1.0}, {D4, 1.0}, {C5, 2.0}, {_A4, 1.0}, {FS4, 1.0}
            }
        },

        // measure 4: theme: the staccato opening, up to the high note
        {
            {
                {G4, 1.0}, {FS4, 1.0}, {G4, 1.0}, {FS4, 1.0}, {G4, 2.0}, {FS4, 2.0}, {_A4, 2.0}, {D4, 1.0},
                {G4, 1.0}, {B4, 4.0}
            }
        },

        // measure 5: the falling run and the held leading note
        {
            {
                {C5, 1.0}, {B4, 1.0}, {C5, 1.0}, {B4, 1.0}, {_A4, 1.0}, {G4, 1.0}, {D4, 2.0}, {G4, 4.0},
                {FS4, 4.0}
            }
        },

        // measure 6: answer
        {
            {
                {B4, 1.0}, {E4, 1.0}, {E4, 1.0}, {E4, 1.0}, {E4, 2.0}, {D4, 2.0}, {B4, 1.0}, {E4, 1.0},
                {E4, 1.0}, {E4, 1.0}, {E4, 2.0}, {D4, 2.0}
            }
        },

        // measure 7: and back round
        {
            {
                {B4, 1.0}, {G4, 1.0}, {G4, 1.0}, {G4, 1.0}, {G4, 1.0}, {FS4, 1.0}, {_A4, 1.0}, {G4, 1.0},
                {G4, 1.0}, {FS4, 1.0}, {E4, 1.0}, {D4, 1.0}, {C5, 2.0}, {_A4, 1.0}, {FS4, 1.0}
            }
        },

        // measure 8: theme once more
        {
            {
                {G4, 1.0}, {FS4, 1.0}, {G4, 1.0}, {FS4, 1.0}, {G4, 2.0}, {FS4, 2.0}, {_A4, 2.0}, {D4, 1.0},
                {G4, 1.0}, {B4, 4.0}
            }
        },

        // measure 9: the run, landing on the home note
        {
            {
                {C5, 1.0}, {B4, 1.0}, {C5, 1.0}, {B4, 1.0}, {_A4, 1.0}, {G4, 1.0}, {D4, 2.0}, {G4, 8.0}
            }
        }
    };

    return score;
}
