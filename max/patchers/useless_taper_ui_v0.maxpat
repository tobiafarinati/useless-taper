{
  "patcher": {
    "fileversion": 1,
    "appversion": {
      "major": 9,
      "minor": 0,
      "revision": 0,
      "architecture": "x64",
      "modernui": 1
    },
    "classnamespace": "box",
    "rect": [
      80,
      80,
      980,
      620
    ],
    "bglocked": 0,
    "openinpresentation": 1,
    "default_fontsize": 12,
    "default_fontface": 0,
    "default_fontname": "Arial",
    "gridonopen": 1,
    "gridsize": [
      10,
      10
    ],
    "boxes": [
      {
        "box": {
          "id": "mic-in",
          "maxclass": "newobj",
          "text": "adc~ 1 2",
          "patching_rect": [
            30,
            55,
            80,
            22
          ],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "engine",
          "maxclass": "newobj",
          "text": "useless.taper~",
          "patching_rect": [
            185,
            115,
            110,
            22
          ],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "audio-out",
          "maxclass": "newobj",
          "text": "ezdac~",
          "patching_rect": [
            185,
            215,
            90,
            22
          ],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "audio-status-switch",
          "maxclass": "newobj",
          "text": "adstatus switch",
          "patching_rect": [
            235,
            305,
            105,
            22
          ],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "mic-label",
          "maxclass": "comment",
          "text": "Mic input",
          "patching_rect": [
            30,
            82,
            80,
            20
          ],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "audio-autostart",
          "maxclass": "newobj",
          "text": "loadbang",
          "patching_rect": [
            185,
            180,
            80,
            22
          ],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "audio-autostart-defer",
          "maxclass": "newobj",
          "text": "deferlow",
          "patching_rect": [
            185,
            245,
            80,
            22
          ],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "audio-autostart-delay",
          "maxclass": "newobj",
          "text": "delay 500",
          "patching_rect": [
            185,
            275,
            80,
            22
          ],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "audio-autostart-on",
          "maxclass": "message",
          "text": "1",
          "patching_rect": [
            185,
            305,
            35,
            22
          ],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "snapshot-msg",
          "maxclass": "message",
          "text": "snapshot",
          "patching_rect": [
            115,
            455,
            68,
            22
          ],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "snapshot-auto-load",
          "maxclass": "newobj",
          "text": "loadmess 1",
          "patching_rect": [
            30,
            455,
            80,
            22
          ],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "snapshot-auto",
          "maxclass": "newobj",
          "text": "qmetro 100",
          "patching_rect": [
            30,
            485,
            78,
            22
          ],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "timeline",
          "maxclass": "jsui",
          "text": "jsui useless_taper_timeline.js",
          "filename": "useless_taper_timeline.js",
          "patching_rect": [
            30,
            360,
            620,
            170
          ],
          "presentation": 1,
          "presentation_rect": [
            30,
            230,
            578,
            190
          ]
        }
      },
      {
        "box": {
          "id": "mic-meter-label",
          "maxclass": "comment",
          "text": "mic",
          "patching_rect": [
            30,
            115,
            40,
            20
          ],
          "presentation": 1,
          "presentation_rect": [
            454,
            56,
            32,
            20
          ]
        }
      },
      {
        "box": {
          "id": "mic-meter",
          "maxclass": "meter~",
          "patching_rect": [
            75,
            110,
            100,
            16
          ],
          "presentation": 1,
          "presentation_rect": [
            492,
            58,
            108,
            16
          ]
        }
      },
      {
        "box": {
          "id": "out-meter-label",
          "maxclass": "comment",
          "text": "out",
          "patching_rect": [
            185,
            250,
            40,
            20
          ],
          "presentation": 1,
          "presentation_rect": [
            454,
            84,
            32,
            20
          ]
        }
      },
      {
        "box": {
          "id": "out-meter",
          "maxclass": "meter~",
          "patching_rect": [
            230,
            250,
            100,
            16
          ],
          "presentation": 1,
          "presentation_rect": [
            492,
            86,
            108,
            16
          ]
        }
      },
      {
        "box": {
          "id": "play",
          "maxclass": "message",
          "text": "play",
          "patching_rect": [
            360,
            40,
            45,
            22
          ],
          "presentation": 1,
          "presentation_rect": [
            134,
            54,
            58,
            26
          ]
        }
      },
      {
        "box": {
          "id": "stop",
          "maxclass": "message",
          "text": "stop",
          "patching_rect": [
            415,
            40,
            45,
            22
          ],
          "presentation": 1,
          "presentation_rect": [
            200,
            54,
            58,
            26
          ]
        }
      },
      {
        "box": {
          "id": "rec-start",
          "maxclass": "message",
          "text": "record",
          "patching_rect": [
            470,
            40,
            112,
            22
          ],
          "presentation": 1,
          "presentation_rect": [
            30,
            54,
            90,
            26
          ]
        }
      },
      {
        "box": {
          "id": "reverse-toggle",
          "maxclass": "toggle",
          "patching_rect": [
            590,
            40,
            24,
            24
          ],
          "presentation": 1,
          "presentation_rect": [
            276,
            56,
            24,
            24
          ]
        }
      },
      {
        "box": {
          "id": "reverse-msg",
          "maxclass": "newobj",
          "text": "prepend reverse",
          "patching_rect": [
            620,
            40,
            100,
            22
          ],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "reverse-label",
          "maxclass": "comment",
          "text": "rev",
          "patching_rect": [
            590,
            15,
            40,
            20
          ],
          "presentation": 1,
          "presentation_rect": [
            276,
            34,
            42,
            20
          ]
        }
      },
      {
        "box": {
          "id": "speed-dial",
          "maxclass": "live.dial",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": [
            "",
            "float"
          ],
          "patching_rect": [
            735,
            35,
            44,
            44
          ],
          "presentation": 1,
          "presentation_rect": [
            330,
            64,
            44,
            44
          ],
          "parameter_enable": 1,
          "triangle": 1,
          "varname": "speed_offset",
          "saved_attribute_attributes": {
            "valueof": {
              "parameter_exponent": 1,
              "parameter_initial": [
                0
              ],
              "parameter_initial_enable": 1,
              "parameter_longname": "speed offset",
              "parameter_mmax": 100,
              "parameter_mmin": -100,
              "parameter_shortname": "speed",
              "parameter_speedlim": 0,
              "parameter_steps": 0,
              "parameter_type": 0,
              "parameter_unitstyle": 1
            }
          }
        }
      },
      {
        "box": {
          "id": "speed-scale",
          "maxclass": "newobj",
          "text": "expr (($f1 < 0.) * (1. + ($f1 / 100.) * 0.75)) + (($f1 >= 0.) * (1. + ($f1 / 100.) * 3.))",
          "patching_rect": [
            790,
            40,
            330,
            22
          ],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "speed-msg",
          "maxclass": "newobj",
          "text": "prepend speed",
          "patching_rect": [
            925,
            70,
            95,
            22
          ],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "speed-default",
          "maxclass": "newobj",
          "text": "loadmess 0.",
          "patching_rect": [
            735,
            90,
            90,
            22
          ],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "speed-label",
          "maxclass": "comment",
          "text": "speed",
          "patching_rect": [
            735,
            15,
            50,
            20
          ],
          "presentation": 1,
          "presentation_rect": [
            330,
            44,
            50,
            20
          ]
        }
      },
      {
        "box": {
          "id": "split",
          "maxclass": "message",
          "text": "split",
          "patching_rect": [
            360,
            85,
            48,
            22
          ],
          "presentation": 1,
          "presentation_rect": [
            30,
            150,
            58,
            26
          ]
        }
      },
      {
        "box": {
          "id": "lift",
          "maxclass": "message",
          "text": "lift",
          "patching_rect": [
            415,
            85,
            42,
            22
          ],
          "presentation": 1,
          "presentation_rect": [
            206,
            150,
            58,
            26
          ]
        }
      },
      {
        "box": {
          "id": "drop",
          "maxclass": "message",
          "text": "drop",
          "patching_rect": [
            470,
            85,
            45,
            22
          ],
          "presentation": 1,
          "presentation_rect": [
            272,
            150,
            58,
            26
          ]
        }
      },
      {
        "box": {
          "id": "join",
          "maxclass": "message",
          "text": "join",
          "patching_rect": [
            590,
            85,
            45,
            22
          ],
          "presentation": 1,
          "presentation_rect": [
            438,
            150,
            58,
            26
          ]
        }
      },
      {
        "box": {
          "id": "reverse-region",
          "maxclass": "message",
          "text": "reverse_region",
          "patching_rect": [
            590,
            120,
            98,
            22
          ],
          "presentation": 1,
          "presentation_rect": [
            504,
            150,
            118,
            26
          ]
        }
      },
      {
        "box": {
          "id": "merge-drop",
          "maxclass": "message",
          "text": "merge_drop",
          "patching_rect": [
            525,
            85,
            60,
            22
          ],
          "presentation": 1,
          "presentation_rect": [
            338,
            150,
            92,
            26
          ]
        }
      },
      {
        "box": {
          "id": "undo",
          "maxclass": "message",
          "text": "undo",
          "patching_rect": [
            645,
            85,
            50,
            22
          ],
          "presentation": 1,
          "presentation_rect": [
            636,
            150,
            58,
            26
          ]
        }
      },
      {
        "box": {
          "id": "redo",
          "maxclass": "message",
          "text": "redo",
          "patching_rect": [
            705,
            85,
            50,
            22
          ],
          "presentation": 1,
          "presentation_rect": [
            702,
            150,
            58,
            26
          ]
        }
      },
      {
        "box": {
          "id": "bounce",
          "maxclass": "message",
          "text": "bounce",
          "patching_rect": [
            765,
            85,
            62,
            22
          ],
          "presentation": 1,
          "presentation_rect": [
            772,
            150,
            70,
            26
          ]
        }
      },
      {
        "box": {
          "id": "resample",
          "maxclass": "message",
          "text": "resample",
          "patching_rect": [
            835,
            85,
            74,
            22
          ],
          "presentation": 1,
          "presentation_rect": [
            850,
            150,
            82,
            26
          ]
        }
      },
      {
        "box": {
          "id": "grid-bpm",
          "maxclass": "flonum",
          "minimum": 1,
          "patching_rect": [
            30,
            545,
            58,
            22
          ],
          "presentation": 1,
          "presentation_rect": [
            660,
            64,
            58,
            22
          ]
        }
      },
      {
        "box": {
          "id": "grid-bpm-label",
          "maxclass": "comment",
          "text": "bpm",
          "patching_rect": [
            30,
            520,
            42,
            20
          ],
          "presentation": 1,
          "presentation_rect": [
            660,
            44,
            42,
            20
          ]
        }
      },
      {
        "box": {
          "id": "grid-bars",
          "maxclass": "number",
          "minimum": 1,
          "patching_rect": [
            100,
            545,
            48,
            22
          ],
          "presentation": 1,
          "presentation_rect": [
            730,
            64,
            48,
            22
          ]
        }
      },
      {
        "box": {
          "id": "grid-bars-label",
          "maxclass": "comment",
          "text": "bar",
          "patching_rect": [
            100,
            520,
            42,
            20
          ],
          "presentation": 1,
          "presentation_rect": [
            730,
            44,
            42,
            20
          ]
        }
      },
      {
        "box": {
          "id": "grid-division",
          "maxclass": "message",
          "text": "1/16",
          "patching_rect": [
            160,
            545,
            48,
            22
          ],
          "presentation": 1,
          "presentation_rect": [
            790,
            64,
            58,
            22
          ]
        }
      },
      {
        "box": {
          "id": "grid-division-label",
          "maxclass": "comment",
          "text": "division",
          "patching_rect": [
            160,
            520,
            42,
            20
          ],
          "presentation": 1,
          "presentation_rect": [
            790,
            44,
            74,
            20
          ]
        }
      },
      {
        "box": {
          "id": "grid-pak",
          "maxclass": "newobj",
          "text": "pak 120. 4 0",
          "patching_rect": [
            220,
            545,
            96,
            22
          ],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "grid-prepend",
          "maxclass": "newobj",
          "text": "prepend grid",
          "patching_rect": [
            325,
            545,
            92,
            22
          ],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "grid-bpm-default",
          "maxclass": "newobj",
          "text": "loadmess 120.",
          "patching_rect": [
            30,
            575,
            92,
            22
          ],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "grid-bars-default",
          "maxclass": "newobj",
          "text": "loadmess 4",
          "patching_rect": [
            130,
            575,
            80,
            22
          ],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "grid-mode-default",
          "maxclass": "newobj",
          "text": "loadmess 0",
          "patching_rect": [
            220,
            575,
            80,
            22
          ],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "grid-division-default",
          "maxclass": "newobj",
          "text": "loadmess 16",
          "patching_rect": [
            310,
            575,
            88,
            22
          ],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "grid-division-snap",
          "maxclass": "newobj",
          "text": "js useless_taper_grid_division.js",
          "patching_rect": [
            310,
            605,
            190,
            22
          ],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "prev-bar",
          "maxclass": "message",
          "text": "<",
          "patching_rect": [
            430,
            545,
            92,
            22
          ],
          "presentation": 1,
          "presentation_rect": [
            860,
            64,
            34,
            22
          ]
        }
      },
      {
        "box": {
          "id": "next-bar",
          "maxclass": "message",
          "text": ">",
          "patching_rect": [
            530,
            545,
            88,
            22
          ],
          "presentation": 1,
          "presentation_rect": [
            902,
            64,
            34,
            22
          ]
        }
      },
      {
        "box": {
          "id": "split-grid-beat",
          "maxclass": "message",
          "text": "split grid",
          "patching_rect": [
            630,
            545,
            82,
            22
          ],
          "presentation": 1,
          "presentation_rect": [
            96,
            150,
            96,
            26
          ]
        }
      },
      {
        "box": {
          "id": "split-grid-label",
          "maxclass": "comment",
          "text": "split grid",
          "patching_rect": [
            720,
            545,
            82,
            22
          ],
          "presentation": 0,
          "presentation_rect": [
            712,
            184,
            76,
            20
          ]
        }
      },
      {
        "box": {
          "id": "prev-bar-trigger",
          "maxclass": "newobj",
          "text": "t b",
          "patching_rect": [
            430,
            605,
            38,
            22
          ],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "next-bar-trigger",
          "maxclass": "newobj",
          "text": "t b",
          "patching_rect": [
            530,
            605,
            38,
            22
          ],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "split-grid-trigger",
          "maxclass": "newobj",
          "text": "t b",
          "patching_rect": [
            630,
            605,
            38,
            22
          ],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "prev-bar-msg",
          "maxclass": "message",
          "text": "jump_grid -1 2",
          "patching_rect": [
            430,
            575,
            92,
            22
          ],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "next-bar-msg",
          "maxclass": "message",
          "text": "jump_grid 1 2",
          "patching_rect": [
            530,
            575,
            88,
            22
          ],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "split-grid-store",
          "maxclass": "newobj",
          "text": "i 16",
          "patching_rect": [
            630,
            575,
            52,
            22
          ],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "split-grid-prepend",
          "maxclass": "newobj",
          "text": "prepend split_grid",
          "patching_rect": [
            690,
            575,
            120,
            22
          ],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "save-button",
          "maxclass": "button",
          "patching_rect": [
            765,
            120,
            24,
            24
          ],
          "presentation": 1,
          "presentation_rect": [
            30,
            470,
            24,
            24
          ]
        }
      },
      {
        "box": {
          "id": "save-label",
          "maxclass": "comment",
          "text": "Save",
          "patching_rect": [
            795,
            122,
            48,
            20
          ],
          "presentation": 1,
          "presentation_rect": [
            60,
            472,
            60,
            20
          ]
        }
      },
      {
        "box": {
          "id": "save-dialog",
          "maxclass": "newobj",
          "text": "savedialog utprj",
          "patching_rect": [
            765,
            150,
            112,
            22
          ],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "save-prepend",
          "maxclass": "newobj",
          "text": "prepend save",
          "patching_rect": [
            765,
            180,
            92,
            22
          ],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "load-button",
          "maxclass": "button",
          "patching_rect": [
            875,
            120,
            24,
            24
          ],
          "presentation": 1,
          "presentation_rect": [
            136,
            470,
            24,
            24
          ]
        }
      },
      {
        "box": {
          "id": "load-label",
          "maxclass": "comment",
          "text": "Load",
          "patching_rect": [
            905,
            122,
            48,
            20
          ],
          "presentation": 1,
          "presentation_rect": [
            166,
            472,
            60,
            20
          ]
        }
      },
      {
        "box": {
          "id": "load-dialog",
          "maxclass": "newobj",
          "text": "opendialog utprj",
          "patching_rect": [
            875,
            150,
            112,
            22
          ],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "load-prepend",
          "maxclass": "newobj",
          "text": "prepend load",
          "patching_rect": [
            875,
            180,
            92,
            22
          ],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "import-button",
          "maxclass": "button",
          "patching_rect": [
            985,
            120,
            24,
            24
          ],
          "presentation": 1,
          "presentation_rect": [
            242,
            470,
            24,
            24
          ]
        }
      },
      {
        "box": {
          "id": "import-label",
          "maxclass": "comment",
          "text": "Import",
          "patching_rect": [
            1015,
            122,
            58,
            20
          ],
          "presentation": 1,
          "presentation_rect": [
            272,
            472,
            68,
            20
          ]
        }
      },
      {
        "box": {
          "id": "import-dialog",
          "maxclass": "newobj",
          "text": "opendialog",
          "patching_rect": [
            985,
            150,
            90,
            22
          ],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "import-replace",
          "maxclass": "newobj",
          "text": "prepend import_audio",
          "patching_rect": [
            985,
            180,
            112,
            22
          ],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "route",
          "maxclass": "newobj",
          "text": "route transport loop undo clipboard mixer take snapshot_done",
          "patching_rect": [
            345,
            180,
            330,
            22
          ],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "transport-view",
          "maxclass": "message",
          "text": "transport",
          "patching_rect": [
            345,
            230,
            300,
            22
          ],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "loop-view",
          "maxclass": "message",
          "text": "loop",
          "patching_rect": [
            345,
            260,
            220,
            22
          ],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "undo-view",
          "maxclass": "message",
          "text": "undo",
          "patching_rect": [
            345,
            290,
            160,
            22
          ],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "clipboard-view",
          "maxclass": "message",
          "text": "clipboard",
          "patching_rect": [
            345,
            320,
            160,
            22
          ],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "take-view",
          "maxclass": "message",
          "text": "take",
          "patching_rect": [
            705,
            230,
            150,
            22
          ],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "title",
          "maxclass": "comment",
          "text": "Useless Taper v0",
          "patching_rect": [
            30,
            20,
            160,
            20
          ],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "section-transport",
          "maxclass": "comment",
          "text": "transport",
          "patching_rect": [
            30,
            24,
            90,
            20
          ],
          "presentation": 1,
          "presentation_rect": [
            30,
            24,
            90,
            20
          ]
        }
      },
      {
        "box": {
          "id": "section-speed",
          "maxclass": "comment",
          "text": "speed",
          "patching_rect": [
            300,
            24,
            70,
            20
          ],
          "presentation": 1,
          "presentation_rect": [
            300,
            24,
            70,
            20
          ]
        }
      },
      {
        "box": {
          "id": "section-levels",
          "maxclass": "comment",
          "text": "levels",
          "patching_rect": [
            454,
            24,
            70,
            20
          ],
          "presentation": 1,
          "presentation_rect": [
            454,
            24,
            70,
            20
          ]
        }
      },
      {
        "box": {
          "id": "section-grid",
          "maxclass": "comment",
          "text": "grid",
          "patching_rect": [
            660,
            24,
            70,
            20
          ],
          "presentation": 1,
          "presentation_rect": [
            660,
            24,
            70,
            20
          ]
        }
      },
      {
        "box": {
          "id": "section-edit",
          "maxclass": "comment",
          "text": "edit",
          "patching_rect": [
            30,
            122,
            60,
            20
          ],
          "presentation": 1,
          "presentation_rect": [
            30,
            122,
            60,
            20
          ]
        }
      },
      {
        "box": {
          "id": "section-print",
          "maxclass": "comment",
          "text": "print",
          "patching_rect": [
            772,
            122,
            60,
            20
          ],
          "presentation": 1,
          "presentation_rect": [
            772,
            122,
            60,
            20
          ]
        }
      },
      {
        "box": {
          "id": "section-timeline",
          "maxclass": "comment",
          "text": "timeline",
          "patching_rect": [
            30,
            204,
            80,
            20
          ],
          "presentation": 1,
          "presentation_rect": [
            30,
            204,
            80,
            20
          ]
        }
      },
      {
        "box": {
          "id": "section-project",
          "maxclass": "comment",
          "text": "project",
          "patching_rect": [
            30,
            552,
            80,
            20
          ],
          "presentation": 1,
          "presentation_rect": [
            30,
            442,
            80,
            20
          ]
        }
      },
      {
        "box": {
          "id": "normalize-region",
          "maxclass": "message",
          "text": "normalize_region 1.",
          "patching_rect": [
            695,
            120,
            120,
            22
          ],
          "presentation": 1,
          "presentation_rect": [
            636,
            184,
            136,
            26
          ]
        }
      },
      {
        "box": {
          "id": "section-mixer",
          "maxclass": "comment",
          "text": "mixer",
          "patching_rect": [
            360,
            650,
            70,
            20
          ],
          "presentation": 1,
          "presentation_rect": [
            390,
            442,
            80,
            20
          ]
        }
      },
      {
        "box": {
          "id": "mixer-t1-label",
          "maxclass": "comment",
          "text": "T1",
          "patching_rect": [
            360,
            680,
            32,
            20
          ],
          "presentation": 1,
          "presentation_rect": [
            390,
            468,
            28,
            20
          ]
        }
      },
      {
        "box": {
          "id": "track1-level-dial",
          "maxclass": "live.dial",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": [
            "",
            "float"
          ],
          "patching_rect": [
            392,
            675,
            44,
            44
          ],
          "presentation": 1,
          "presentation_rect": [
            418,
            462,
            44,
            44
          ],
          "parameter_enable": 1,
          "triangle": 1,
          "varname": "t1_level",
          "saved_attribute_attributes": {
            "valueof": {
              "parameter_exponent": 1,
              "parameter_initial": [
                1
              ],
              "parameter_initial_enable": 1,
              "parameter_longname": "t1 level",
              "parameter_mmax": 2,
              "parameter_mmin": 0,
              "parameter_shortname": "T1 lvl",
              "parameter_speedlim": 0,
              "parameter_steps": 0,
              "parameter_type": 0,
              "parameter_unitstyle": 1
            }
          }
        }
      },
      {
        "box": {
          "id": "track1-level-label",
          "maxclass": "comment",
          "text": "lvl",
          "patching_rect": [
            392,
            720,
            34,
            20
          ],
          "presentation": 1,
          "presentation_rect": [
            424,
            508,
            34,
            20
          ]
        }
      },
      {
        "box": {
          "id": "track1-level-msg",
          "maxclass": "message",
          "text": "track_level 0 $1",
          "patching_rect": [
            392,
            745,
            96,
            22
          ]
        }
      },
      {
        "box": {
          "id": "track1-pan-dial",
          "maxclass": "live.dial",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": [
            "",
            "float"
          ],
          "patching_rect": [
            442,
            675,
            44,
            44
          ],
          "presentation": 1,
          "presentation_rect": [
            466,
            462,
            44,
            44
          ],
          "parameter_enable": 1,
          "triangle": 1,
          "varname": "t1_pan",
          "saved_attribute_attributes": {
            "valueof": {
              "parameter_exponent": 1,
              "parameter_initial": [
                0
              ],
              "parameter_initial_enable": 1,
              "parameter_longname": "t1 pan",
              "parameter_mmax": 1,
              "parameter_mmin": -1,
              "parameter_shortname": "T1 pan",
              "parameter_speedlim": 0,
              "parameter_steps": 0,
              "parameter_type": 0,
              "parameter_unitstyle": 1
            }
          }
        }
      },
      {
        "box": {
          "id": "track1-pan-label",
          "maxclass": "comment",
          "text": "pan",
          "patching_rect": [
            442,
            720,
            34,
            20
          ],
          "presentation": 1,
          "presentation_rect": [
            472,
            508,
            34,
            20
          ]
        }
      },
      {
        "box": {
          "id": "track1-pan-msg",
          "maxclass": "message",
          "text": "track_pan 0 $1",
          "patching_rect": [
            442,
            775,
            90,
            22
          ]
        }
      },
      {
        "box": {
          "id": "track1-mute-toggle",
          "maxclass": "toggle",
          "patching_rect": [
            492,
            683,
            24,
            24
          ],
          "presentation": 1,
          "presentation_rect": [
            510,
            472,
            24,
            24
          ]
        }
      },
      {
        "box": {
          "id": "track1-mute-label",
          "maxclass": "comment",
          "text": "M",
          "patching_rect": [
            492,
            720,
            24,
            20
          ],
          "presentation": 1,
          "presentation_rect": [
            514,
            508,
            20,
            20
          ]
        }
      },
      {
        "box": {
          "id": "track1-mute-msg",
          "maxclass": "message",
          "text": "track_mute 0 $1",
          "patching_rect": [
            492,
            805,
            92,
            22
          ]
        }
      },
      {
        "box": {
          "id": "mixer-t2-label",
          "maxclass": "comment",
          "text": "T2",
          "patching_rect": [
            515,
            680,
            32,
            20
          ],
          "presentation": 1,
          "presentation_rect": [
            525,
            468,
            28,
            20
          ]
        }
      },
      {
        "box": {
          "id": "track2-level-dial",
          "maxclass": "live.dial",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": [
            "",
            "float"
          ],
          "patching_rect": [
            547,
            675,
            44,
            44
          ],
          "presentation": 1,
          "presentation_rect": [
            553,
            462,
            44,
            44
          ],
          "parameter_enable": 1,
          "triangle": 1,
          "varname": "t2_level",
          "saved_attribute_attributes": {
            "valueof": {
              "parameter_exponent": 1,
              "parameter_initial": [
                1
              ],
              "parameter_initial_enable": 1,
              "parameter_longname": "t2 level",
              "parameter_mmax": 2,
              "parameter_mmin": 0,
              "parameter_shortname": "T2 lvl",
              "parameter_speedlim": 0,
              "parameter_steps": 0,
              "parameter_type": 0,
              "parameter_unitstyle": 1
            }
          }
        }
      },
      {
        "box": {
          "id": "track2-level-label",
          "maxclass": "comment",
          "text": "lvl",
          "patching_rect": [
            547,
            720,
            34,
            20
          ],
          "presentation": 1,
          "presentation_rect": [
            559,
            508,
            34,
            20
          ]
        }
      },
      {
        "box": {
          "id": "track2-level-msg",
          "maxclass": "message",
          "text": "track_level 1 $1",
          "patching_rect": [
            547,
            745,
            96,
            22
          ]
        }
      },
      {
        "box": {
          "id": "track2-pan-dial",
          "maxclass": "live.dial",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": [
            "",
            "float"
          ],
          "patching_rect": [
            597,
            675,
            44,
            44
          ],
          "presentation": 1,
          "presentation_rect": [
            601,
            462,
            44,
            44
          ],
          "parameter_enable": 1,
          "triangle": 1,
          "varname": "t2_pan",
          "saved_attribute_attributes": {
            "valueof": {
              "parameter_exponent": 1,
              "parameter_initial": [
                0
              ],
              "parameter_initial_enable": 1,
              "parameter_longname": "t2 pan",
              "parameter_mmax": 1,
              "parameter_mmin": -1,
              "parameter_shortname": "T2 pan",
              "parameter_speedlim": 0,
              "parameter_steps": 0,
              "parameter_type": 0,
              "parameter_unitstyle": 1
            }
          }
        }
      },
      {
        "box": {
          "id": "track2-pan-label",
          "maxclass": "comment",
          "text": "pan",
          "patching_rect": [
            597,
            720,
            34,
            20
          ],
          "presentation": 1,
          "presentation_rect": [
            607,
            508,
            34,
            20
          ]
        }
      },
      {
        "box": {
          "id": "track2-pan-msg",
          "maxclass": "message",
          "text": "track_pan 1 $1",
          "patching_rect": [
            597,
            775,
            90,
            22
          ]
        }
      },
      {
        "box": {
          "id": "track2-mute-toggle",
          "maxclass": "toggle",
          "patching_rect": [
            647,
            683,
            24,
            24
          ],
          "presentation": 1,
          "presentation_rect": [
            645,
            472,
            24,
            24
          ]
        }
      },
      {
        "box": {
          "id": "track2-mute-label",
          "maxclass": "comment",
          "text": "M",
          "patching_rect": [
            647,
            720,
            24,
            20
          ],
          "presentation": 1,
          "presentation_rect": [
            649,
            508,
            20,
            20
          ]
        }
      },
      {
        "box": {
          "id": "track2-mute-msg",
          "maxclass": "message",
          "text": "track_mute 1 $1",
          "patching_rect": [
            647,
            805,
            92,
            22
          ]
        }
      },
      {
        "box": {
          "id": "mixer-t3-label",
          "maxclass": "comment",
          "text": "T3",
          "patching_rect": [
            670,
            680,
            32,
            20
          ],
          "presentation": 1,
          "presentation_rect": [
            660,
            468,
            28,
            20
          ]
        }
      },
      {
        "box": {
          "id": "track3-level-dial",
          "maxclass": "live.dial",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": [
            "",
            "float"
          ],
          "patching_rect": [
            702,
            675,
            44,
            44
          ],
          "presentation": 1,
          "presentation_rect": [
            688,
            462,
            44,
            44
          ],
          "parameter_enable": 1,
          "triangle": 1,
          "varname": "t3_level",
          "saved_attribute_attributes": {
            "valueof": {
              "parameter_exponent": 1,
              "parameter_initial": [
                1
              ],
              "parameter_initial_enable": 1,
              "parameter_longname": "t3 level",
              "parameter_mmax": 2,
              "parameter_mmin": 0,
              "parameter_shortname": "T3 lvl",
              "parameter_speedlim": 0,
              "parameter_steps": 0,
              "parameter_type": 0,
              "parameter_unitstyle": 1
            }
          }
        }
      },
      {
        "box": {
          "id": "track3-level-label",
          "maxclass": "comment",
          "text": "lvl",
          "patching_rect": [
            702,
            720,
            34,
            20
          ],
          "presentation": 1,
          "presentation_rect": [
            694,
            508,
            34,
            20
          ]
        }
      },
      {
        "box": {
          "id": "track3-level-msg",
          "maxclass": "message",
          "text": "track_level 2 $1",
          "patching_rect": [
            702,
            745,
            96,
            22
          ]
        }
      },
      {
        "box": {
          "id": "track3-pan-dial",
          "maxclass": "live.dial",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": [
            "",
            "float"
          ],
          "patching_rect": [
            752,
            675,
            44,
            44
          ],
          "presentation": 1,
          "presentation_rect": [
            736,
            462,
            44,
            44
          ],
          "parameter_enable": 1,
          "triangle": 1,
          "varname": "t3_pan",
          "saved_attribute_attributes": {
            "valueof": {
              "parameter_exponent": 1,
              "parameter_initial": [
                0
              ],
              "parameter_initial_enable": 1,
              "parameter_longname": "t3 pan",
              "parameter_mmax": 1,
              "parameter_mmin": -1,
              "parameter_shortname": "T3 pan",
              "parameter_speedlim": 0,
              "parameter_steps": 0,
              "parameter_type": 0,
              "parameter_unitstyle": 1
            }
          }
        }
      },
      {
        "box": {
          "id": "track3-pan-label",
          "maxclass": "comment",
          "text": "pan",
          "patching_rect": [
            752,
            720,
            34,
            20
          ],
          "presentation": 1,
          "presentation_rect": [
            742,
            508,
            34,
            20
          ]
        }
      },
      {
        "box": {
          "id": "track3-pan-msg",
          "maxclass": "message",
          "text": "track_pan 2 $1",
          "patching_rect": [
            752,
            775,
            90,
            22
          ]
        }
      },
      {
        "box": {
          "id": "track3-mute-toggle",
          "maxclass": "toggle",
          "patching_rect": [
            802,
            683,
            24,
            24
          ],
          "presentation": 1,
          "presentation_rect": [
            780,
            472,
            24,
            24
          ]
        }
      },
      {
        "box": {
          "id": "track3-mute-label",
          "maxclass": "comment",
          "text": "M",
          "patching_rect": [
            802,
            720,
            24,
            20
          ],
          "presentation": 1,
          "presentation_rect": [
            784,
            508,
            20,
            20
          ]
        }
      },
      {
        "box": {
          "id": "track3-mute-msg",
          "maxclass": "message",
          "text": "track_mute 2 $1",
          "patching_rect": [
            802,
            805,
            92,
            22
          ]
        }
      },
      {
        "box": {
          "id": "mixer-t4-label",
          "maxclass": "comment",
          "text": "T4",
          "patching_rect": [
            825,
            680,
            32,
            20
          ],
          "presentation": 1,
          "presentation_rect": [
            795,
            468,
            28,
            20
          ]
        }
      },
      {
        "box": {
          "id": "track4-level-dial",
          "maxclass": "live.dial",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": [
            "",
            "float"
          ],
          "patching_rect": [
            857,
            675,
            44,
            44
          ],
          "presentation": 1,
          "presentation_rect": [
            823,
            462,
            44,
            44
          ],
          "parameter_enable": 1,
          "triangle": 1,
          "varname": "t4_level",
          "saved_attribute_attributes": {
            "valueof": {
              "parameter_exponent": 1,
              "parameter_initial": [
                1
              ],
              "parameter_initial_enable": 1,
              "parameter_longname": "t4 level",
              "parameter_mmax": 2,
              "parameter_mmin": 0,
              "parameter_shortname": "T4 lvl",
              "parameter_speedlim": 0,
              "parameter_steps": 0,
              "parameter_type": 0,
              "parameter_unitstyle": 1
            }
          }
        }
      },
      {
        "box": {
          "id": "track4-level-label",
          "maxclass": "comment",
          "text": "lvl",
          "patching_rect": [
            857,
            720,
            34,
            20
          ],
          "presentation": 1,
          "presentation_rect": [
            829,
            508,
            34,
            20
          ]
        }
      },
      {
        "box": {
          "id": "track4-level-msg",
          "maxclass": "message",
          "text": "track_level 3 $1",
          "patching_rect": [
            857,
            745,
            96,
            22
          ]
        }
      },
      {
        "box": {
          "id": "track4-pan-dial",
          "maxclass": "live.dial",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": [
            "",
            "float"
          ],
          "patching_rect": [
            907,
            675,
            44,
            44
          ],
          "presentation": 1,
          "presentation_rect": [
            871,
            462,
            44,
            44
          ],
          "parameter_enable": 1,
          "triangle": 1,
          "varname": "t4_pan",
          "saved_attribute_attributes": {
            "valueof": {
              "parameter_exponent": 1,
              "parameter_initial": [
                0
              ],
              "parameter_initial_enable": 1,
              "parameter_longname": "t4 pan",
              "parameter_mmax": 1,
              "parameter_mmin": -1,
              "parameter_shortname": "T4 pan",
              "parameter_speedlim": 0,
              "parameter_steps": 0,
              "parameter_type": 0,
              "parameter_unitstyle": 1
            }
          }
        }
      },
      {
        "box": {
          "id": "track4-pan-label",
          "maxclass": "comment",
          "text": "pan",
          "patching_rect": [
            907,
            720,
            34,
            20
          ],
          "presentation": 1,
          "presentation_rect": [
            877,
            508,
            34,
            20
          ]
        }
      },
      {
        "box": {
          "id": "track4-pan-msg",
          "maxclass": "message",
          "text": "track_pan 3 $1",
          "patching_rect": [
            907,
            775,
            90,
            22
          ]
        }
      },
      {
        "box": {
          "id": "track4-mute-toggle",
          "maxclass": "toggle",
          "patching_rect": [
            957,
            683,
            24,
            24
          ],
          "presentation": 1,
          "presentation_rect": [
            915,
            472,
            24,
            24
          ]
        }
      },
      {
        "box": {
          "id": "track4-mute-label",
          "maxclass": "comment",
          "text": "M",
          "patching_rect": [
            957,
            720,
            24,
            20
          ],
          "presentation": 1,
          "presentation_rect": [
            919,
            508,
            20,
            20
          ]
        }
      },
      {
        "box": {
          "id": "track4-mute-msg",
          "maxclass": "message",
          "text": "track_mute 3 $1",
          "patching_rect": [
            957,
            805,
            92,
            22
          ]
        }
      }
    ],
    "lines": [
      {
        "patchline": {
          "source": [
            "mic-in",
            0
          ],
          "destination": [
            "engine",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "mic-in",
            1
          ],
          "destination": [
            "engine",
            1
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "mic-in",
            0
          ],
          "destination": [
            "mic-meter",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "engine",
            0
          ],
          "destination": [
            "audio-out",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "engine",
            1
          ],
          "destination": [
            "audio-out",
            1
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "engine",
            0
          ],
          "destination": [
            "out-meter",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "audio-autostart",
            0
          ],
          "destination": [
            "audio-autostart-defer",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "audio-autostart-defer",
            0
          ],
          "destination": [
            "audio-autostart-delay",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "audio-autostart-delay",
            0
          ],
          "destination": [
            "audio-autostart-on",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "audio-autostart-on",
            0
          ],
          "destination": [
            "audio-out",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "audio-autostart-on",
            0
          ],
          "destination": [
            "audio-status-switch",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "snapshot-auto-load",
            0
          ],
          "destination": [
            "snapshot-auto",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "snapshot-auto",
            0
          ],
          "destination": [
            "snapshot-msg",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "snapshot-msg",
            0
          ],
          "destination": [
            "engine",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "play",
            0
          ],
          "destination": [
            "engine",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "stop",
            0
          ],
          "destination": [
            "engine",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "rec-start",
            0
          ],
          "destination": [
            "engine",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "reverse-toggle",
            0
          ],
          "destination": [
            "reverse-msg",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "reverse-msg",
            0
          ],
          "destination": [
            "engine",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "speed-dial",
            0
          ],
          "destination": [
            "speed-scale",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "speed-scale",
            0
          ],
          "destination": [
            "speed-msg",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "speed-msg",
            0
          ],
          "destination": [
            "engine",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "speed-default",
            0
          ],
          "destination": [
            "speed-dial",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "grid-bpm",
            0
          ],
          "destination": [
            "grid-pak",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "grid-bars",
            0
          ],
          "destination": [
            "grid-pak",
            1
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "grid-mode-default",
            0
          ],
          "destination": [
            "grid-pak",
            2
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "grid-pak",
            0
          ],
          "destination": [
            "grid-prepend",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "grid-prepend",
            0
          ],
          "destination": [
            "engine",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "grid-bpm-default",
            0
          ],
          "destination": [
            "grid-bpm",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "grid-bars-default",
            0
          ],
          "destination": [
            "grid-bars",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "grid-division-default",
            0
          ],
          "destination": [
            "grid-division-snap",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "grid-division",
            0
          ],
          "destination": [
            "grid-division-snap",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "grid-division-snap",
            1
          ],
          "destination": [
            "grid-division",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "grid-division-snap",
            0
          ],
          "destination": [
            "split-grid-store",
            1
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "prev-bar",
            0
          ],
          "destination": [
            "prev-bar-trigger",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "prev-bar-trigger",
            0
          ],
          "destination": [
            "prev-bar-msg",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "prev-bar-msg",
            0
          ],
          "destination": [
            "engine",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "next-bar",
            0
          ],
          "destination": [
            "next-bar-trigger",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "next-bar-trigger",
            0
          ],
          "destination": [
            "next-bar-msg",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "next-bar-msg",
            0
          ],
          "destination": [
            "engine",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "split-grid-beat",
            0
          ],
          "destination": [
            "split-grid-trigger",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "split-grid-trigger",
            0
          ],
          "destination": [
            "split-grid-store",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "split-grid-store",
            0
          ],
          "destination": [
            "split-grid-prepend",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "split-grid-prepend",
            0
          ],
          "destination": [
            "engine",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "split",
            0
          ],
          "destination": [
            "engine",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "lift",
            0
          ],
          "destination": [
            "engine",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "drop",
            0
          ],
          "destination": [
            "engine",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "merge-drop",
            0
          ],
          "destination": [
            "engine",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "join",
            0
          ],
          "destination": [
            "engine",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "reverse-region",
            0
          ],
          "destination": [
            "engine",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "undo",
            0
          ],
          "destination": [
            "engine",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "redo",
            0
          ],
          "destination": [
            "engine",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "bounce",
            0
          ],
          "destination": [
            "engine",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "resample",
            0
          ],
          "destination": [
            "engine",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "save-button",
            0
          ],
          "destination": [
            "save-dialog",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "save-dialog",
            0
          ],
          "destination": [
            "save-prepend",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "save-prepend",
            0
          ],
          "destination": [
            "engine",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "load-button",
            0
          ],
          "destination": [
            "load-dialog",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "load-dialog",
            0
          ],
          "destination": [
            "load-prepend",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "load-prepend",
            0
          ],
          "destination": [
            "engine",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "import-button",
            0
          ],
          "destination": [
            "import-dialog",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "import-dialog",
            0
          ],
          "destination": [
            "import-replace",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "import-replace",
            0
          ],
          "destination": [
            "engine",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "engine",
            2
          ],
          "destination": [
            "route",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "engine",
            2
          ],
          "destination": [
            "timeline",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "timeline",
            0
          ],
          "destination": [
            "engine",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "route",
            0
          ],
          "destination": [
            "transport-view",
            1
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "route",
            1
          ],
          "destination": [
            "loop-view",
            1
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "route",
            2
          ],
          "destination": [
            "undo-view",
            1
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "route",
            3
          ],
          "destination": [
            "clipboard-view",
            1
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "route",
            5
          ],
          "destination": [
            "take-view",
            1
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "normalize-region",
            0
          ],
          "destination": [
            "engine",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "track1-level-dial",
            0
          ],
          "destination": [
            "track1-level-msg",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "track1-level-msg",
            0
          ],
          "destination": [
            "engine",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "track1-pan-dial",
            0
          ],
          "destination": [
            "track1-pan-msg",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "track1-pan-msg",
            0
          ],
          "destination": [
            "engine",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "track1-mute-toggle",
            0
          ],
          "destination": [
            "track1-mute-msg",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "track1-mute-msg",
            0
          ],
          "destination": [
            "engine",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "track2-level-dial",
            0
          ],
          "destination": [
            "track2-level-msg",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "track2-level-msg",
            0
          ],
          "destination": [
            "engine",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "track2-pan-dial",
            0
          ],
          "destination": [
            "track2-pan-msg",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "track2-pan-msg",
            0
          ],
          "destination": [
            "engine",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "track2-mute-toggle",
            0
          ],
          "destination": [
            "track2-mute-msg",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "track2-mute-msg",
            0
          ],
          "destination": [
            "engine",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "track3-level-dial",
            0
          ],
          "destination": [
            "track3-level-msg",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "track3-level-msg",
            0
          ],
          "destination": [
            "engine",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "track3-pan-dial",
            0
          ],
          "destination": [
            "track3-pan-msg",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "track3-pan-msg",
            0
          ],
          "destination": [
            "engine",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "track3-mute-toggle",
            0
          ],
          "destination": [
            "track3-mute-msg",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "track3-mute-msg",
            0
          ],
          "destination": [
            "engine",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "track4-level-dial",
            0
          ],
          "destination": [
            "track4-level-msg",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "track4-level-msg",
            0
          ],
          "destination": [
            "engine",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "track4-pan-dial",
            0
          ],
          "destination": [
            "track4-pan-msg",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "track4-pan-msg",
            0
          ],
          "destination": [
            "engine",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "track4-mute-toggle",
            0
          ],
          "destination": [
            "track4-mute-msg",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "track4-mute-msg",
            0
          ],
          "destination": [
            "engine",
            0
          ]
        }
      }
    ]
  }
}
