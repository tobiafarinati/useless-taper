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
    "rect": [100.0, 100.0, 620.0, 260.0],
    "bglocked": 0,
    "openinpresentation": 0,
    "default_fontsize": 12.0,
    "default_fontface": 0,
    "default_fontname": "Arial",
    "gridonopen": 1,
    "gridsize": [15.0, 15.0],
    "boxes": [
      {
        "box": {
          "id": "obj-1",
          "maxclass": "newobj",
          "text": "plugin~ 1 2",
          "patching_rect": [40.0, 40.0, 80.0, 22.0]
        }
      },
      {
        "box": {
          "id": "obj-2",
          "maxclass": "newobj",
          "text": "useless.taper~",
          "patching_rect": [200.0, 80.0, 100.0, 22.0]
        }
      },
      {
        "box": {
          "id": "obj-3",
          "maxclass": "newobj",
          "text": "plugout~ 1 2",
          "patching_rect": [200.0, 155.0, 85.0, 22.0]
        }
      },
      {
        "box": {
          "id": "obj-4",
          "maxclass": "message",
          "text": "play",
          "patching_rect": [340.0, 35.0, 45.0, 22.0]
        }
      },
      {
        "box": {
          "id": "obj-5",
          "maxclass": "message",
          "text": "stop",
          "patching_rect": [390.0, 35.0, 45.0, 22.0]
        }
      },
      {
        "box": {
          "id": "obj-6",
          "maxclass": "message",
          "text": "record_start 0 0",
          "patching_rect": [340.0, 70.0, 110.0, 22.0]
        }
      },
      {
        "box": {
          "id": "obj-7",
          "maxclass": "message",
          "text": "record_stop",
          "patching_rect": [460.0, 70.0, 85.0, 22.0]
        }
      },
      {
        "box": {
          "id": "obj-8",
          "maxclass": "message",
          "text": "snapshot",
          "patching_rect": [340.0, 105.0, 70.0, 22.0]
        }
      },
      {
        "box": {
          "id": "obj-9",
          "maxclass": "newobj",
          "text": "print useless_taper_snapshot",
          "patching_rect": [335.0, 155.0, 165.0, 22.0]
        }
      }
    ],
    "lines": [
      {
        "patchline": {
          "source": ["obj-1", 0],
          "destination": ["obj-2", 0]
        }
      },
      {
        "patchline": {
          "source": ["obj-1", 1],
          "destination": ["obj-2", 1]
        }
      },
      {
        "patchline": {
          "source": ["obj-2", 0],
          "destination": ["obj-3", 0]
        }
      },
      {
        "patchline": {
          "source": ["obj-2", 1],
          "destination": ["obj-3", 1]
        }
      },
      {
        "patchline": {
          "source": ["obj-4", 0],
          "destination": ["obj-2", 0]
        }
      },
      {
        "patchline": {
          "source": ["obj-5", 0],
          "destination": ["obj-2", 0]
        }
      },
      {
        "patchline": {
          "source": ["obj-6", 0],
          "destination": ["obj-2", 0]
        }
      },
      {
        "patchline": {
          "source": ["obj-7", 0],
          "destination": ["obj-2", 0]
        }
      },
      {
        "patchline": {
          "source": ["obj-8", 0],
          "destination": ["obj-2", 0]
        }
      },
      {
        "patchline": {
          "source": ["obj-2", 2],
          "destination": ["obj-9", 0]
        }
      }
    ]
  }
}
