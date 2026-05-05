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
          "id": "plugin",
          "maxclass": "newobj",
          "text": "plugin~ 1 2",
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
          "id": "plugout",
          "maxclass": "newobj",
          "text": "plugout~ 1 2",
          "patching_rect": [185.0, 215.0, 90.0, 22.0],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "poll",
          "maxclass": "newobj",
          "text": "metro 100",
          "patching_rect": [30.0, 455.0, 70.0, 22.0],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "poll-toggle",
          "maxclass": "toggle",
          "patching_rect": [30.0, 420.0, 24.0, 24.0],
          "presentation": 1,
          "presentation_rect": [30.0, 28.0, 24.0, 24.0]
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
          "id": "play",
          "maxclass": "message",
          "text": "play",
          "patching_rect": [360.0, 40.0, 45.0, 22.0],
          "presentation": 1,
          "presentation_rect": [30.0, 70.0, 58.0, 26.0]
        }
      },
      {
        "box": {
          "id": "stop",
          "maxclass": "message",
          "text": "stop",
          "patching_rect": [415.0, 40.0, 45.0, 22.0],
          "presentation": 1,
          "presentation_rect": [96.0, 70.0, 58.0, 26.0]
        }
      },
      {
        "box": {
          "id": "rec-start",
          "maxclass": "message",
          "text": "record_start 0 0",
          "patching_rect": [470.0, 40.0, 112.0, 22.0],
          "presentation": 1,
          "presentation_rect": [162.0, 70.0, 124.0, 26.0]
        }
      },
      {
        "box": {
          "id": "rec-stop",
          "maxclass": "message",
          "text": "record_stop",
          "patching_rect": [590.0, 40.0, 82.0, 22.0],
          "presentation": 1,
          "presentation_rect": [294.0, 70.0, 88.0, 26.0]
        }
      },
      {
        "box": {
          "id": "seek-zero",
          "maxclass": "message",
          "text": "seek 0",
          "patching_rect": [685.0, 40.0, 55.0, 22.0],
          "presentation": 1,
          "presentation_rect": [390.0, 70.0, 64.0, 26.0]
        }
      },
      {
        "box": {
          "id": "split",
          "maxclass": "message",
          "text": "split",
          "patching_rect": [360.0, 85.0, 48.0, 22.0],
          "presentation": 1,
          "presentation_rect": [30.0, 118.0, 58.0, 26.0]
        }
      },
      {
        "box": {
          "id": "lift",
          "maxclass": "message",
          "text": "lift",
          "patching_rect": [415.0, 85.0, 42.0, 22.0],
          "presentation": 1,
          "presentation_rect": [96.0, 118.0, 58.0, 26.0]
        }
      },
      {
        "box": {
          "id": "drop",
          "maxclass": "message",
          "text": "drop",
          "patching_rect": [470.0, 85.0, 45.0, 22.0],
          "presentation": 1,
          "presentation_rect": [162.0, 118.0, 58.0, 26.0]
        }
      },
      {
        "box": {
          "id": "join",
          "maxclass": "message",
          "text": "join",
          "patching_rect": [525.0, 85.0, 45.0, 22.0],
          "presentation": 1,
          "presentation_rect": [228.0, 118.0, 58.0, 26.0]
        }
      },
      {
        "box": {
          "id": "undo",
          "maxclass": "message",
          "text": "undo",
          "patching_rect": [585.0, 85.0, 50.0, 22.0],
          "presentation": 1,
          "presentation_rect": [294.0, 118.0, 58.0, 26.0]
        }
      },
      {
        "box": {
          "id": "redo",
          "maxclass": "message",
          "text": "redo",
          "patching_rect": [645.0, 85.0, 50.0, 22.0],
          "presentation": 1,
          "presentation_rect": [360.0, 118.0, 58.0, 26.0]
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
          "presentation": 1,
          "presentation_rect": [30.0, 170.0, 360.0, 24.0]
        }
      },
      {
        "box": {
          "id": "loop-view",
          "maxclass": "message",
          "text": "loop",
          "patching_rect": [345.0, 260.0, 220.0, 22.0],
          "presentation": 1,
          "presentation_rect": [30.0, 202.0, 250.0, 24.0]
        }
      },
      {
        "box": {
          "id": "undo-view",
          "maxclass": "message",
          "text": "undo",
          "patching_rect": [345.0, 290.0, 160.0, 22.0],
          "presentation": 1,
          "presentation_rect": [30.0, 234.0, 180.0, 24.0]
        }
      },
      {
        "box": {
          "id": "clipboard-view",
          "maxclass": "message",
          "text": "clipboard",
          "patching_rect": [345.0, 320.0, 160.0, 22.0],
          "presentation": 1,
          "presentation_rect": [30.0, 266.0, 210.0, 24.0]
        }
      },
      {
        "box": {
          "id": "take-print",
          "maxclass": "newobj",
          "text": "print useless_taper_take",
          "patching_rect": [705.0, 230.0, 150.0, 22.0],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "snapshot-print",
          "maxclass": "newobj",
          "text": "print useless_taper_snapshot",
          "patching_rect": [705.0, 265.0, 170.0, 22.0],
          "presentation": 0
        }
      },
      {
        "box": {
          "id": "title",
          "maxclass": "comment",
          "text": "Useless Taper v0",
          "patching_rect": [30.0, 20.0, 160.0, 20.0],
          "presentation": 1,
          "presentation_rect": [64.0, 30.0, 160.0, 20.0]
        }
      }
    ],
    "lines": [
      { "patchline": { "source": ["plugin", 0], "destination": ["engine", 0] } },
      { "patchline": { "source": ["plugin", 1], "destination": ["engine", 1] } },
      { "patchline": { "source": ["engine", 0], "destination": ["plugout", 0] } },
      { "patchline": { "source": ["engine", 1], "destination": ["plugout", 1] } },
      { "patchline": { "source": ["poll-toggle", 0], "destination": ["poll", 0] } },
      { "patchline": { "source": ["poll", 0], "destination": ["snapshot-msg", 0] } },
      { "patchline": { "source": ["snapshot-msg", 0], "destination": ["engine", 0] } },
      { "patchline": { "source": ["play", 0], "destination": ["engine", 0] } },
      { "patchline": { "source": ["stop", 0], "destination": ["engine", 0] } },
      { "patchline": { "source": ["rec-start", 0], "destination": ["engine", 0] } },
      { "patchline": { "source": ["rec-stop", 0], "destination": ["engine", 0] } },
      { "patchline": { "source": ["seek-zero", 0], "destination": ["engine", 0] } },
      { "patchline": { "source": ["split", 0], "destination": ["engine", 0] } },
      { "patchline": { "source": ["lift", 0], "destination": ["engine", 0] } },
      { "patchline": { "source": ["drop", 0], "destination": ["engine", 0] } },
      { "patchline": { "source": ["join", 0], "destination": ["engine", 0] } },
      { "patchline": { "source": ["undo", 0], "destination": ["engine", 0] } },
      { "patchline": { "source": ["redo", 0], "destination": ["engine", 0] } },
      { "patchline": { "source": ["engine", 2], "destination": ["route", 0] } },
      { "patchline": { "source": ["route", 0], "destination": ["transport-view", 1] } },
      { "patchline": { "source": ["route", 1], "destination": ["loop-view", 1] } },
      { "patchline": { "source": ["route", 2], "destination": ["undo-view", 1] } },
      { "patchline": { "source": ["route", 3], "destination": ["clipboard-view", 1] } },
      { "patchline": { "source": ["route", 4], "destination": ["take-print", 0] } },
      { "patchline": { "source": ["route", 5], "destination": ["snapshot-print", 0] } }
    ]
  }
}
