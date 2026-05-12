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
      59,
      106,
      1000,
      700
    ],
    "gridsize": [
      15,
      15
    ],
    "boxes": [
      {
        "box": {
          "id": "obj-8",
          "maxclass": "panel",
          "numinlets": 1,
          "numoutlets": 0,
          "patching_rect": [
            519,
            406,
            128,
            128
          ],
          "presentation": 1,
          "presentation_rect": [
            519,
            406,
            128,
            128
          ]
        }
      },
      {
        "box": {
          "id": "obj-6",
          "maxclass": "live.dial",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": [
            "",
            "float"
          ],
          "parameter_enable": 1,
          "patching_rect": [
            619,
            333.5,
            41,
            48
          ],
          "presentation": 1,
          "presentation_rect": [
            619,
            333.5,
            41,
            48
          ],
          "saved_attribute_attributes": {
            "valueof": {
              "parameter_longname": "live.dial",
              "parameter_modmode": 3,
              "parameter_osc_name": "<default>",
              "parameter_shortname": "live.dial",
              "parameter_type": 0,
              "parameter_unitstyle": 0
            }
          },
          "varname": "live.dial"
        }
      },
      {
        "box": {
          "id": "obj-4",
          "maxclass": "live.text",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": [
            "",
            ""
          ],
          "parameter_enable": 1,
          "patching_rect": [
            561,
            350,
            44,
            15
          ],
          "presentation": 1,
          "presentation_rect": [
            561,
            350,
            44,
            15
          ],
          "saved_attribute_attributes": {
            "valueof": {
              "parameter_enum": [
                "val1",
                "val2"
              ],
              "parameter_longname": "live.text",
              "parameter_mmax": 1,
              "parameter_modmode": 0,
              "parameter_osc_name": "<default>",
              "parameter_shortname": "live.text",
              "parameter_type": 2
            }
          },
          "varname": "live.text"
        }
      },
      {
        "box": {
          "id": "obj-2",
          "maxclass": "live.numbox",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": [
            "",
            "float"
          ],
          "parameter_enable": 1,
          "patching_rect": [
            500,
            350,
            44,
            15
          ],
          "presentation": 1,
          "presentation_rect": [
            500,
            350,
            44,
            15
          ],
          "saved_attribute_attributes": {
            "valueof": {
              "parameter_longname": "live.numbox",
              "parameter_modmode": 3,
              "parameter_osc_name": "<default>",
              "parameter_shortname": "live.numbox",
              "parameter_type": 0,
              "parameter_unitstyle": 0
            }
          },
          "varname": "live.numbox"
        }
      },
      {
        "box": {
          "id": "live_text_default_labeled",
          "maxclass": "live.text",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": [
            "",
            ""
          ],
          "parameter_enable": 1,
          "patching_rect": [
            561,
            380,
            44,
            15
          ],
          "presentation": 1,
          "presentation_rect": [
            561,
            380,
            44,
            15
          ],
          "saved_attribute_attributes": {
            "valueof": {
              "parameter_enum": [
                "val1",
                "val2"
              ],
              "parameter_longname": "live_text_default_labeled",
              "parameter_mmax": 1,
              "parameter_modmode": 0,
              "parameter_osc_name": "<default>",
              "parameter_shortname": "play",
              "parameter_type": 2
            }
          },
          "varname": "live_text_default_labeled",
          "text": "play",
          "texton": "play"
        }
      },
      {
        "box": {
          "id": "live_text_rounded_zero",
          "maxclass": "live.text",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": [
            "",
            ""
          ],
          "parameter_enable": 1,
          "patching_rect": [
            611,
            380,
            44,
            15
          ],
          "presentation": 1,
          "presentation_rect": [
            611,
            380,
            44,
            15
          ],
          "saved_attribute_attributes": {
            "valueof": {
              "parameter_enum": [
                "val1",
                "val2"
              ],
              "parameter_longname": "live_text_rounded_zero",
              "parameter_mmax": 1,
              "parameter_modmode": 0,
              "parameter_osc_name": "<default>",
              "parameter_shortname": "play",
              "parameter_type": 2
            }
          },
          "varname": "live_text_rounded_zero",
          "text": "play",
          "texton": "play",
          "rounded": 0
        }
      },
      {
        "box": {
          "id": "live_text_appearance_zero",
          "maxclass": "live.text",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": [
            "",
            ""
          ],
          "parameter_enable": 1,
          "patching_rect": [
            661,
            380,
            44,
            15
          ],
          "presentation": 1,
          "presentation_rect": [
            661,
            380,
            44,
            15
          ],
          "saved_attribute_attributes": {
            "valueof": {
              "parameter_enum": [
                "val1",
                "val2"
              ],
              "parameter_longname": "live_text_appearance_zero",
              "parameter_mmax": 1,
              "parameter_modmode": 0,
              "parameter_osc_name": "<default>",
              "parameter_shortname": "play",
              "parameter_type": 2
            }
          },
          "varname": "live_text_appearance_zero",
          "text": "play",
          "texton": "play",
          "appearance": 0,
          "rounded": 0
        }
      },
      {
        "box": {
          "id": "live_text_button_mode",
          "maxclass": "live.text",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": [
            "",
            ""
          ],
          "parameter_enable": 1,
          "patching_rect": [
            711,
            380,
            44,
            15
          ],
          "presentation": 1,
          "presentation_rect": [
            711,
            380,
            44,
            15
          ],
          "saved_attribute_attributes": {
            "valueof": {
              "parameter_enum": [
                "val1",
                "val2"
              ],
              "parameter_longname": "live_text_button_mode",
              "parameter_mmax": 1,
              "parameter_modmode": 0,
              "parameter_osc_name": "<default>",
              "parameter_shortname": "play",
              "parameter_type": 2
            }
          },
          "varname": "live_text_button_mode",
          "text": "play",
          "texton": "play",
          "mode": 0,
          "rounded": 0
        }
      },
      {
        "box": {
          "id": "test_button_live",
          "maxclass": "live.text",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": [
            "",
            ""
          ],
          "parameter_enable": 1,
          "patching_rect": [
            500,
            430,
            44,
            15
          ],
          "presentation": 1,
          "presentation_rect": [
            500,
            430,
            44,
            15
          ],
          "saved_attribute_attributes": {
            "valueof": {
              "parameter_enum": [
                "val1",
                "val2"
              ],
              "parameter_longname": "test_button_live",
              "parameter_mmax": 1,
              "parameter_modmode": 0,
              "parameter_osc_name": "<default>",
              "parameter_shortname": "play",
              "parameter_type": 2
            }
          },
          "varname": "test_button_live",
          "text": "play",
          "texton": "play",
          "mode": 0,
          "rounded": 0
        }
      },
      {
        "box": {
          "id": "test_button_trigger",
          "maxclass": "newobj",
          "text": "t b",
          "patching_rect": [
            500,
            460,
            32,
            22
          ]
        }
      },
      {
        "box": {
          "id": "test_button_message",
          "maxclass": "message",
          "text": "play",
          "patching_rect": [
            500,
            490,
            45,
            22
          ]
        }
      },
      {
        "box": {
          "id": "test_button_print",
          "maxclass": "newobj",
          "text": "print live_text_button_test",
          "patching_rect": [
            500,
            520,
            160,
            22
          ]
        }
      },
      {
        "box": {
          "id": "test_toggle_live",
          "maxclass": "live.text",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": [
            "",
            ""
          ],
          "parameter_enable": 1,
          "patching_rect": [
            570,
            430,
            44,
            15
          ],
          "presentation": 1,
          "presentation_rect": [
            570,
            430,
            44,
            15
          ],
          "saved_attribute_attributes": {
            "valueof": {
              "parameter_enum": [
                "val1",
                "val2"
              ],
              "parameter_longname": "test_toggle_live",
              "parameter_mmax": 1,
              "parameter_modmode": 0,
              "parameter_osc_name": "<default>",
              "parameter_shortname": "M",
              "parameter_type": 2
            }
          },
          "varname": "test_toggle_live",
          "text": "M",
          "texton": "M",
          "mode": 1,
          "rounded": 0
        }
      },
      {
        "box": {
          "id": "test_toggle_message",
          "maxclass": "message",
          "text": "mute $1",
          "patching_rect": [
            570,
            490,
            60,
            22
          ]
        }
      },
      {
        "box": {
          "id": "test_toggle_print",
          "maxclass": "newobj",
          "text": "print live_text_toggle_test",
          "patching_rect": [
            570,
            520,
            160,
            22
          ]
        }
      },
      {
        "box": {
          "id": "test_note",
          "maxclass": "comment",
          "text": "test: live.text -> print",
          "patching_rect": [
            500,
            405,
            180,
            20
          ],
          "presentation": 1,
          "presentation_rect": [
            500,
            405,
            180,
            20
          ]
        }
      }
    ],
    "lines": [
      {
        "patchline": {
          "source": [
            "test_button_live",
            0
          ],
          "destination": [
            "test_button_trigger",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "test_button_trigger",
            0
          ],
          "destination": [
            "test_button_message",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "test_button_message",
            0
          ],
          "destination": [
            "test_button_print",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "test_toggle_live",
            0
          ],
          "destination": [
            "test_toggle_message",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "test_toggle_message",
            0
          ],
          "destination": [
            "test_toggle_print",
            0
          ]
        }
      }
    ],
    "originid": "pat-21",
    "parameters": {
      "obj-2": [
        "live.numbox",
        "live.numbox",
        0
      ],
      "obj-4": [
        "live.text",
        "live.text",
        0
      ],
      "obj-6": [
        "live.dial",
        "live.dial",
        0
      ],
      "parameterbanks": {
        "0": {
          "index": 0,
          "name": "",
          "parameters": [
            "-",
            "-",
            "-",
            "-",
            "-",
            "-",
            "-",
            "-"
          ]
        }
      },
      "inherited_shortname": 1
    },
    "dependency_cache": [],
    "autosave": 0
  }
}
