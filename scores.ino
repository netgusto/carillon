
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
                {C5, 4.0}, {C5, 2.0}, {C5, 4.0}, {_A4, 2.0}, {AS4, 7.0}, {Rest, 5.0} // Voice 1
            },
//            {
//                {G4, 4.0}, {G4, 2.0}, {G4, 4.0}, {E4, 2.0}, {F4, 7.0}, {Rest, 5.0}   // Voice 2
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
    // Same eighth-note duration: 2.7 / 8.0
    score.eighth_note_duration_seconds = 2.7 / 8.0;

    // Build the melody as nested vectors: melody[measure][voice] = vector<NoteDuration>
    score.melody = {

        // measure 0
        {
            {
                {G4, 2.5}, {G4, 2.0}, {F4, 2.0}, {C4, 1.0}, {G4, 1.0}, {G4, 1.0}, {_A4, 1.0}, {F4, 2.0}
            }
        },

        // measure 1
        {
            {
                {C4, 2.0}, {C4, 1.0}, {G4, 1.0}, {G4, 1.0}, {_A4, 1.0}, {F4, 2.0}, {F4, 2.0}, {F4, 1.0},
                {E4, 1.0}, {F4, 1.0}, {E4, 1.0}, {D4, 6.0}
            }
        },

        // measure 2
        {
            {
                {_A4, 2.5}, {G4, 3.0}, {D4, 1.0}, {_A4, 1.0}, {AS4, 1.0}, {_A4, 1.0}, {G4, 3.0}
            }
        },

        // measure 3
        {
            {
                {F4, 2.0}, {E4, 1.0}, {E4, 1.0}, {E4, 1.0}, {E4, 2.0}, {F4, 2.0}, {E4, 2.0}, {C4, 4.0}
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
                {F4, 1.0}, {F4, 1.0}, {F4, 2.0},
                {E4, 1.0}, {E4, 1.0}, {E4, 2.0}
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
                {F4, 1.0}, {F4, 1.0}, {F4, 2.0},
                {F4, 1.0}, {E4, 1.0}, {E4, 2.0}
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
                {D4, 0.8}, {D4, 0.8}, {E4, 1.5}, {G4, 1.5},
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
                {FS4, 0.8}, {E4, 2.5}
            }
        },

        // measure 6
        {
            {
                {D4, 0.8}, {D4, 0.8}, {E4, 1.4}, {G4, 1.4},
                {FS4, 1.4}, {G4, 2.5}
            }
        }
    };

    return score;
}

Score rocking_around() {
    Score score;
    // eighth_note_duration_seconds = 2.15 / 8.0
    score.eighth_note_duration_seconds = 2.15 / 8.0;

    // Build the melody: melody[measureIndex][voiceIndex] = vector<NoteDuration>
    score.melody = {

        // measure 0
        {
            {
                {F4, 1.0}, {D4, 1.0}, {F4, 1.0}, {G4, 3.0}, {G4, 2.0}
            }
        },

        // measure 1
        {
            {
                {F4, 1.0}, {F4, 2.0}, {G4, 2.0}, {F4, 1.0}, {G4, 2.0}
            }
        },

        // measure 2
        {
            {
                {_A4, 1.0}, {_A4, 1.0}, {G4, 2.0}, {F4, 1.0},
                {DS4, 2.0}, {C4, 8.0}
            }
        },

        // measure 3
        {
            {
                {G4, 1.0}, {DS4, 1.0}, {G4, 1.0}, {_A4, 3.0}, {_A4, 2.0}
            }
        },

        // measure 4
        {
            {
                {G4, 1.0}, {G4, 2.0}, {_A4, 2.0}, {G4, 1.0}, {_A4, 2.0}
            }
        },

        // measure 5
        {
            {
                {F4, 2.0}, {G4, 2.0}, {F4, 1.0}, {G4, 2.0}, {D4, 8.0}
            }
        },

        // measure 6
        {
            {
                {F4, 1.0}, {D4, 1.0}, {F4, 1.0}, {G4, 3.0}, {G4, 2.0}
            }
        },

        // measure 7
        {
            {
                {F4, 1.0}, {F4, 2.0}, {G4, 2.0}, {F4, 1.0}, {G4, 2.0}
            }
        },

        // measure 8
        {
            {
                {_A4, 1.0}, {_A4, 1.0}, {G4, 2.0}, {F4, 1.0},
                {DS4, 2.0}, {C4, 6.0}
            }
        },

        // measure 9
        {
            {
                {G4, 1.0}, {DS4, 1.0}, {G4, 1.0}, {_A4, 2.0},
                {G4, 1.0}, {_A4, 2.0}
            }
        },

        // measure 10
        {
            {
                {G4, 1.0}, {G4, 2.0}, {_A4, 2.0}, {G4, 1.0}, {_A4, 2.0}
            }
        },

        // measure 11
        {
            {
                {F4, 3.5}, {FS4, 3.5}, {G4, 3.5}, {_A4, 1.25},
                {F4, 1.75}, {C5, 2.0}, {AS4, 6.0}
            }
        }
    };

    return score;
}


Score petit_papa_noel() {
    Score score;
    // Matching the Rust code: 2.6 / 8.0
    score.eighth_note_duration_seconds = 2.6 / 8.0;

    // Build the melody: melody[measureIndex][voiceIndex] = vector<NoteDuration>
    score.melody = {
//        // measure 0
//        {
//            {
//                {C4, 2.0}, {F4, 2.0}, {F4, 2.0}, {F4, 2.0}, {G4, 1.9}, {F4, 4.0}
//            }
//        },
//
//        // measure 1
//        {
//            {
//                {F4, 1.0}, {G4, 1.0}, {_A4, 2.0}, {_A4, 2.0}, {_A4, 2.0}, {AS4, 1.9}, {_A4, 4.0}
//            }
//        },
//
//        // measure 2
//        {
//            {
//                {G4, 1.9}, {F4, 2.5}, {F4, 1.0}, {F4, 1.0}, {F4, 1.0}, {E4, 1.0}, {D4, 1.0}, {C4, 4.0}
//            }
//        },
//
//        // measure 3
//        {
//            {
//                {C4, 1.0}, {C4, 1.0}, {F4, 2.8}, {F4, 1.0}, {F4, 1.0}, {E4, 1.0}, {F4, 1.0}, {G4, 5.0}
//            }
//        },

        // measure 4
        {
            {
                {C4, 2.0}, {F4, 2.0}, {F4, 2.0}, {F4, 2.0}, {G4, 2.0}, {F4, 4.0}
            }
        },

        // measure 5
        {
            {
                {F4, 1.0}, {G4, 1.0}, {_A4, 2.0}, {_A4, 2.0}, {_A4, 2.0}, {AS4, 1.9}, {_A4, 4.0}
            }
        },

        // measure 6
        {
            {
                {G4, 1.9}, {F4, 2.5}, {F4, 1.0}, {F4, 1.0}, {F4, 1.0}, {E4, 1.0}, {D4, 1.0}, {C4, 4.0}
            }
        },

        // measure 7
        {
            {
                {C4, 1.0}, {C4, 1.0}, {F4, 2.8}, {F4, 1.0}, {F4, 1.0}, {G4, 1.0}, {G4, 1.0}, {F4, 4.0}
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
