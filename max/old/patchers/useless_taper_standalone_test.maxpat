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
    "rect": [120.0, 120.0, 760.0, 420.0],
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
          "id": "tone",
          "maxclass": "newobj",
          "text": "cycle~ 220",
          "patching_rect": [45.0, 75.0, 70.0, 22.0]
        }
      },
      {
        "box": {
          "id": "gain",
          "maxclass": "newobj",
          "text": "*~ 0.15",
          "patching_rect": [45.0, 115.0, 55.0, 22.0]
        }
      },
      {
        "box": {
          "id": "engine",
          "maxclass": "newobj",
          "text": "useless.taper~",
          "patching_rect": [185.0, 115.0, 105.0, 22.0]
        }
      },
      {
        "box": {
          "id": "dac",
          "maxclass": "newobj",
          "text": "ezdac~",
          "patching_rect": [185.0, 225.0, 55.0, 22.0],
          "presentation": 1,
          "presentation_rect": [30.0, 30.0, 55.0, 30.0]
        }
      },
      {
        "box": {
          "id": "rec-start",
          "maxclass": "message",
          "text": "record_start 0 0",
          "patching_rect": [345.0, 65.0, 112.0, 22.0],
          "presentation": 1,
          "presentation_rect": [30.0, 85.0, 125.0, 26.0]
        }
      },
      {
        "box": {
          "id": "rec-stop",
          "maxclass": "message",
          "text": "record_stop",
          "patching_rect": [470.0, 65.0, 82.0, 22.0],
          "presentation": 1,
          "presentation_rect": [165.0, 85.0, 90.0, 26.0]
        }
      },
      {
        "box": {
          "id": "seek",
          "maxclass": "message",
          "text": "seek 0",
          "patching_rect": [345.0, 105.0, 55.0, 22.0],
          "presentation": 1,
          "presentation_rect": [30.0, 125.0, 65.0, 26.0]
        }
      },
      {
        "box": {
          "id": "play",
          "maxclass": "message",
          "text": "play",
          "patching_rect": [410.0, 105.0, 45.0, 22.0],
          "presentation": 1,
          "presentation_rect": [105.0, 125.0, 58.0, 26.0]
        }
      },
      {
        "box": {
          "id": "stop",
          "maxclass": "message",
          "text": "stop",
          "patching_rect": [465.0, 105.0, 45.0, 22.0],
          "presentation": 1,
          "presentation_rect": [173.0, 125.0, 58.0, 26.0]
        }
      },
      {
        "box": {
          "id": "snapshot",
          "maxclass": "message",
          "text": "snapshot",
          "patching_rect": [345.0, 145.0, 70.0, 22.0],
          "presentation": 1,
          "presentation_rect": [30.0, 165.0, 75.0, 26.0]
        }
      },
      {
        "box": {
          "id": "route",
          "maxclass": "newobj",
          "text": "route transport loop undo clipboard take snapshot_done",
          "patching_rect": [345.0, 200.0, 330.0, 22.0]
        }
      },
      {
        "box": {
          "id": "print-take",
          "maxclass": "newobj",
          "text": "print useless_taper_take",
          "patching_rect": [345.0, 250.0, 155.0, 22.0]
        }
      },
      {
        "box": {
          "id": "print-snapshot",
          "maxclass": "newobj",
          "text": "print useless_taper_snapshot",
          "patching_rect": [345.0, 285.0, 175.0, 22.0]
        }
      },
      {
        "box": {
          "id": "title",
          "maxclass": "comment",
          "text": "Standalone test: turn ezdac on, record tone, stop, seek 0, play",
          "patching_rect": [30.0, 25.0, 360.0, 20.0],
          "presentation": 1,
          "presentation_rect": [95.0, 35.0, 380.0, 20.0]
        }
      }
    ],
    "lines": [
      { "patchline": { "source": ["tone", 0], "destination": ["gain", 0] } },
      { "patchline": { "source": ["gain", 0], "destination": ["engine", 0] } },
      { "patchline": { "source": ["gain", 0], "destination": ["engine", 1] } },
      { "patchline": { "source": ["engine", 0], "destination": ["dac", 0] } },
      { "patchline": { "source": ["engine", 1], "destination": ["dac", 1] } },
      { "patchline": { "source": ["rec-start", 0], "destination": ["engine", 0] } },
      { "patchline": { "source": ["rec-stop", 0], "destination": ["engine", 0] } },
      { "patchline": { "source": ["seek", 0], "destination": ["engine", 0] } },
      { "patchline": { "source": ["play", 0], "destination": ["engine", 0] } },
      { "patchline": { "source": ["stop", 0], "destination": ["engine", 0] } },
      { "patchline": { "source": ["snapshot", 0], "destination": ["engine", 0] } },
      { "patchline": { "source": ["engine", 2], "destination": ["route", 0] } },
      { "patchline": { "source": ["route", 4], "destination": ["print-take", 0] } },
      { "patchline": { "source": ["route", 5], "destination": ["print-snapshot", 0] } }
    ]
  }
}
