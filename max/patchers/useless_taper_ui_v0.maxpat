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
    "rect": [80.0, 80.0, 980.0, 620.0],
    "bglocked": 0,
    "openinpresentation": 1,
    "default_fontsize": 12.0,
    "default_fontface": 0,
    "default_fontname": "Arial",
    "gridonopen": 1,
    "gridsize": [10.0, 10.0],
    "boxes": [
      {
        "box": {
          "id": "mic-in",
          "maxclass": "newobj",
          "text": "adc~ 1 2",
          "patching_rect": [30.0, 55.0, 80.0, 22.0],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "engine",
          "maxclass": "newobj",
          "text": "useless.taper~",
          "patching_rect": [185.0, 115.0, 110.0, 22.0],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "audio-out",
          "maxclass": "newobj",
          "text": "ezdac~",
          "patching_rect": [185.0, 215.0, 90.0, 22.0],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "audio-status-switch",
          "maxclass": "newobj",
          "text": "adstatus switch",
          "patching_rect": [235.0, 305.0, 105.0, 22.0],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "mic-label",
          "maxclass": "comment",
          "text": "Mic input",
          "patching_rect": [30.0, 82.0, 80.0, 20.0],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "audio-autostart",
          "maxclass": "newobj",
          "text": "loadbang",
          "patching_rect": [185.0, 180.0, 80.0, 22.0],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "audio-autostart-defer",
          "maxclass": "newobj",
          "text": "deferlow",
          "patching_rect": [185.0, 245.0, 80.0, 22.0],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "audio-autostart-delay",
          "maxclass": "newobj",
          "text": "delay 500",
          "patching_rect": [185.0, 275.0, 80.0, 22.0],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "audio-autostart-on",
          "maxclass": "message",
          "text": "1",
          "patching_rect": [185.0, 305.0, 35.0, 22.0],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "snapshot-msg",
          "maxclass": "message",
          "text": "snapshot",
          "patching_rect": [115.0, 455.0, 68.0, 22.0],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "snapshot-auto-load",
          "maxclass": "newobj",
          "text": "loadmess 1",
          "patching_rect": [30.0, 455.0, 80.0, 22.0],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "snapshot-auto",
          "maxclass": "newobj",
          "text": "qmetro 100",
          "patching_rect": [30.0, 485.0, 78.0, 22.0],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "timeline",
          "maxclass": "jsui",
          "text": "jsui useless_taper_timeline.js",
          "filename": "useless_taper_timeline.js",
          "patching_rect": [30.0, 360.0, 620.0, 170.0],
          "presentation": 1,
          "presentation_rect": [30.0, 196.0, 578.0, 190.0]
        }
      },
      {
        "box": {
          "id": "mic-meter-label",
          "maxclass": "comment",
          "text": "mic",
          "patching_rect": [30.0, 115.0, 40.0, 20.0],
          "presentation": 1,
          "presentation_rect": [462.0, 70.0, 32.0, 20.0]
        }
      },
      {
        "box": {
          "id": "mic-meter",
          "maxclass": "meter~",
          "patching_rect": [75.0, 110.0, 100.0, 16.0],
          "presentation": 1,
          "presentation_rect": [500.0, 72.0, 108.0, 16.0]
        }
      },
      {
        "box": {
          "id": "out-meter-label",
          "maxclass": "comment",
          "text": "out",
          "patching_rect": [185.0, 250.0, 40.0, 20.0],
          "presentation": 1,
          "presentation_rect": [462.0, 96.0, 32.0, 20.0]
        }
      },
      {
        "box": {
          "id": "out-meter",
          "maxclass": "meter~",
          "patching_rect": [230.0, 250.0, 100.0, 16.0],
          "presentation": 1,
          "presentation_rect": [500.0, 98.0, 108.0, 16.0]
        }
      },
      {
        "box": {
          "id": "play",
          "maxclass": "message",
          "text": "play",
          "patching_rect": [360.0, 40.0, 45.0, 22.0],
          "presentation": 1,
          "presentation_rect": [162.0, 70.0, 58.0, 26.0]
        }
      },
      {
        "box": {
          "id": "stop",
          "maxclass": "message",
          "text": "stop",
          "patching_rect": [415.0, 40.0, 45.0, 22.0],
          "presentation": 1,
          "presentation_rect": [228.0, 70.0, 58.0, 26.0]
        }
      },
      {
        "box": {
          "id": "rec-start",
          "maxclass": "message",
          "text": "record",
          "patching_rect": [470.0, 40.0, 112.0, 22.0],
          "presentation": 1,
          "presentation_rect": [30.0, 70.0, 86.0, 26.0]
        }
      },
      {
        "box": {
          "id": "reverse-toggle",
          "maxclass": "toggle",
          "patching_rect": [590.0, 40.0, 24.0, 24.0],
          "presentation": 1,
          "presentation_rect": [304.0, 70.0, 24.0, 24.0]
        }
      },
      {
        "box": {
          "id": "reverse-msg",
          "maxclass": "newobj",
          "text": "prepend reverse",
          "patching_rect": [620.0, 40.0, 100.0, 22.0],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "reverse-label",
          "maxclass": "comment",
          "text": "rev",
          "patching_rect": [590.0, 15.0, 40.0, 20.0],
          "presentation": 1,
          "presentation_rect": [304.0, 48.0, 34.0, 20.0]
        }
      },
      {
        "box": {
          "id": "speed-dial",
          "maxclass": "live.dial",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": ["", "float"],
          "patching_rect": [735.0, 35.0, 44.0, 44.0],
          "presentation": 1,
          "presentation_rect": [350.0, 54.0, 44.0, 44.0],
          "parameter_enable": 1,
          "triangle": 1,
          "varname": "speed_offset",
          "saved_attribute_attributes": {
            "valueof": {
              "parameter_exponent": 1.0,
              "parameter_initial": [0.0],
              "parameter_initial_enable": 1,
              "parameter_longname": "speed offset",
              "parameter_mmax": 100.0,
              "parameter_mmin": -100.0,
              "parameter_shortname": "speed",
              "parameter_speedlim": 0.0,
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
          "patching_rect": [790.0, 40.0, 330.0, 22.0],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "speed-msg",
          "maxclass": "newobj",
          "text": "prepend speed",
          "patching_rect": [925.0, 70.0, 95.0, 22.0],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "speed-default",
          "maxclass": "newobj",
          "text": "loadmess 0.",
          "patching_rect": [735.0, 90.0, 90.0, 22.0],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "speed-label",
          "maxclass": "comment",
          "text": "speed",
          "patching_rect": [735.0, 15.0, 50.0, 20.0],
          "presentation": 1,
          "presentation_rect": [350.0, 34.0, 50.0, 20.0]
        }
      },
      {
        "box": {
          "id": "split",
          "maxclass": "message",
          "text": "split",
          "patching_rect": [360.0, 85.0, 48.0, 22.0],
          "presentation": 1,
          "presentation_rect": [30.0, 148.0, 58.0, 26.0]
        }
      },
      {
        "box": {
          "id": "lift",
          "maxclass": "message",
          "text": "lift",
          "patching_rect": [415.0, 85.0, 42.0, 22.0],
          "presentation": 1,
          "presentation_rect": [96.0, 148.0, 58.0, 26.0]
        }
      },
      {
        "box": {
          "id": "drop",
          "maxclass": "message",
          "text": "drop",
          "patching_rect": [470.0, 85.0, 45.0, 22.0],
          "presentation": 1,
          "presentation_rect": [162.0, 148.0, 58.0, 26.0]
        }
      },
      {
        "box": {
          "id": "join",
          "maxclass": "message",
          "text": "join",
          "patching_rect": [590.0, 85.0, 45.0, 22.0],
          "presentation": 1,
          "presentation_rect": [316.0, 148.0, 58.0, 26.0]
        }
      },
      {
        "box": {
          "id": "reverse-region",
          "maxclass": "message",
          "text": "reverse_region",
          "patching_rect": [590.0, 120.0, 98.0, 22.0],
          "presentation": 1,
          "presentation_rect": [682.0, 148.0, 104.0, 26.0]
        }
      },
      {
        "box": {
          "id": "merge-drop",
          "maxclass": "message",
          "text": "merge_drop",
          "patching_rect": [525.0, 85.0, 60.0, 22.0],
          "presentation": 1,
          "presentation_rect": [228.0, 148.0, 82.0, 26.0]
        }
      },
      {
        "box": {
          "id": "undo",
          "maxclass": "message",
          "text": "undo",
          "patching_rect": [645.0, 85.0, 50.0, 22.0],
          "presentation": 1,
          "presentation_rect": [382.0, 148.0, 58.0, 26.0]
        }
      },
      {
        "box": {
          "id": "redo",
          "maxclass": "message",
          "text": "redo",
          "patching_rect": [705.0, 85.0, 50.0, 22.0],
          "presentation": 1,
          "presentation_rect": [448.0, 148.0, 58.0, 26.0]
        }
      },
      {
        "box": {
          "id": "bounce",
          "maxclass": "message",
          "text": "bounce",
          "patching_rect": [765.0, 85.0, 62.0, 22.0],
          "presentation": 1,
          "presentation_rect": [514.0, 148.0, 70.0, 26.0]
        }
      },
      {
        "box": {
          "id": "resample",
          "maxclass": "message",
          "text": "resample",
          "patching_rect": [835.0, 85.0, 74.0, 22.0],
          "presentation": 1,
          "presentation_rect": [592.0, 148.0, 82.0, 26.0]
        }
      },
      {
        "box": {
          "id": "save-button",
          "maxclass": "button",
          "patching_rect": [765.0, 120.0, 24.0, 24.0],
          "presentation": 1,
          "presentation_rect": [30.0, 400.0, 24.0, 24.0]
        }
      },
      {
        "box": {
          "id": "save-label",
          "maxclass": "comment",
          "text": "Save",
          "patching_rect": [795.0, 122.0, 48.0, 20.0],
          "presentation": 1,
          "presentation_rect": [58.0, 402.0, 48.0, 20.0]
        }
      },
      {
        "box": {
          "id": "save-dialog",
          "maxclass": "newobj",
          "text": "savedialog utprj",
          "patching_rect": [765.0, 150.0, 112.0, 22.0],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "save-prepend",
          "maxclass": "newobj",
          "text": "prepend save",
          "patching_rect": [765.0, 180.0, 92.0, 22.0],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "load-button",
          "maxclass": "button",
          "patching_rect": [875.0, 120.0, 24.0, 24.0],
          "presentation": 1,
          "presentation_rect": [116.0, 400.0, 24.0, 24.0]
        }
      },
      {
        "box": {
          "id": "load-label",
          "maxclass": "comment",
          "text": "Load",
          "patching_rect": [905.0, 122.0, 48.0, 20.0],
          "presentation": 1,
          "presentation_rect": [144.0, 402.0, 48.0, 20.0]
        }
      },
      {
        "box": {
          "id": "load-dialog",
          "maxclass": "newobj",
          "text": "opendialog utprj",
          "patching_rect": [875.0, 150.0, 112.0, 22.0],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "load-prepend",
          "maxclass": "newobj",
          "text": "prepend load",
          "patching_rect": [875.0, 180.0, 92.0, 22.0],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "route",
          "maxclass": "newobj",
          "text": "route transport loop undo clipboard take snapshot_done",
          "patching_rect": [345.0, 180.0, 330.0, 22.0],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "transport-view",
          "maxclass": "message",
          "text": "transport",
          "patching_rect": [345.0, 230.0, 300.0, 22.0],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "loop-view",
          "maxclass": "message",
          "text": "loop",
          "patching_rect": [345.0, 260.0, 220.0, 22.0],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "undo-view",
          "maxclass": "message",
          "text": "undo",
          "patching_rect": [345.0, 290.0, 160.0, 22.0],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "clipboard-view",
          "maxclass": "message",
          "text": "clipboard",
          "patching_rect": [345.0, 320.0, 160.0, 22.0],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "take-view",
          "maxclass": "message",
          "text": "take",
          "patching_rect": [705.0, 230.0, 150.0, 22.0],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "title",
          "maxclass": "comment",
          "text": "Useless Taper v0",
          "patching_rect": [30.0, 20.0, 160.0, 20.0],
          "presentation": 0
        }
      }
    ],
    "lines": [
      { "patchline": { "source": ["mic-in", 0], "destination": ["engine", 0] } },
      { "patchline": { "source": ["mic-in", 1], "destination": ["engine", 1] } },
      { "patchline": { "source": ["mic-in", 0], "destination": ["mic-meter", 0] } },
      { "patchline": { "source": ["engine", 0], "destination": ["audio-out", 0] } },
      { "patchline": { "source": ["engine", 1], "destination": ["audio-out", 1] } },
      { "patchline": { "source": ["engine", 0], "destination": ["out-meter", 0] } },
      { "patchline": { "source": ["audio-autostart", 0], "destination": ["audio-autostart-defer", 0] } },
      { "patchline": { "source": ["audio-autostart-defer", 0], "destination": ["audio-autostart-delay", 0] } },
      { "patchline": { "source": ["audio-autostart-delay", 0], "destination": ["audio-autostart-on", 0] } },
      { "patchline": { "source": ["audio-autostart-on", 0], "destination": ["audio-out", 0] } },
      { "patchline": { "source": ["audio-autostart-on", 0], "destination": ["audio-status-switch", 0] } },
      { "patchline": { "source": ["snapshot-auto-load", 0], "destination": ["snapshot-auto", 0] } },
      { "patchline": { "source": ["snapshot-auto", 0], "destination": ["snapshot-msg", 0] } },
      { "patchline": { "source": ["snapshot-msg", 0], "destination": ["engine", 0] } },
      { "patchline": { "source": ["play", 0], "destination": ["engine", 0] } },
      { "patchline": { "source": ["stop", 0], "destination": ["engine", 0] } },
      { "patchline": { "source": ["rec-start", 0], "destination": ["engine", 0] } },
      { "patchline": { "source": ["reverse-toggle", 0], "destination": ["reverse-msg", 0] } },
      { "patchline": { "source": ["reverse-msg", 0], "destination": ["engine", 0] } },
      { "patchline": { "source": ["speed-dial", 0], "destination": ["speed-scale", 0] } },
      { "patchline": { "source": ["speed-scale", 0], "destination": ["speed-msg", 0] } },
      { "patchline": { "source": ["speed-msg", 0], "destination": ["engine", 0] } },
      { "patchline": { "source": ["speed-default", 0], "destination": ["speed-dial", 0] } },
      { "patchline": { "source": ["split", 0], "destination": ["engine", 0] } },
      { "patchline": { "source": ["lift", 0], "destination": ["engine", 0] } },
      { "patchline": { "source": ["drop", 0], "destination": ["engine", 0] } },
      { "patchline": { "source": ["merge-drop", 0], "destination": ["engine", 0] } },
      { "patchline": { "source": ["join", 0], "destination": ["engine", 0] } },
      { "patchline": { "source": ["reverse-region", 0], "destination": ["engine", 0] } },
      { "patchline": { "source": ["undo", 0], "destination": ["engine", 0] } },
      { "patchline": { "source": ["redo", 0], "destination": ["engine", 0] } },
      { "patchline": { "source": ["bounce", 0], "destination": ["engine", 0] } },
      { "patchline": { "source": ["resample", 0], "destination": ["engine", 0] } },
      { "patchline": { "source": ["save-button", 0], "destination": ["save-dialog", 0] } },
      { "patchline": { "source": ["save-dialog", 0], "destination": ["save-prepend", 0] } },
      { "patchline": { "source": ["save-prepend", 0], "destination": ["engine", 0] } },
      { "patchline": { "source": ["load-button", 0], "destination": ["load-dialog", 0] } },
      { "patchline": { "source": ["load-dialog", 0], "destination": ["load-prepend", 0] } },
      { "patchline": { "source": ["load-prepend", 0], "destination": ["engine", 0] } },
      { "patchline": { "source": ["engine", 2], "destination": ["route", 0] } },
      { "patchline": { "source": ["engine", 2], "destination": ["timeline", 0] } },
      { "patchline": { "source": ["timeline", 0], "destination": ["engine", 0] } },
      { "patchline": { "source": ["route", 0], "destination": ["transport-view", 1] } },
      { "patchline": { "source": ["route", 1], "destination": ["loop-view", 1] } },
      { "patchline": { "source": ["route", 2], "destination": ["undo-view", 1] } },
      { "patchline": { "source": ["route", 3], "destination": ["clipboard-view", 1] } },
      { "patchline": { "source": ["route", 4], "destination": ["take-view", 1] } }
    ]
  }
}
