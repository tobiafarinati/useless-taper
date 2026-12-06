# Useless Taper

A four-track tape machine for [Max 9](https://cycling74.com/products/max), inspired by the tape workflow of the Teenage Engineering OP-1.

Record onto a shared timeline, then work on it like tape: lift, drop, split and join takes, loop, reverse and change speed.

> **Status: early prototype.** It runs inside Max 9 on macOS. It is not a standalone app yet.

## Try it

You need macOS and Max 9.

1. Download [`dist/UselessTaper-prototype.zip`](dist/UselessTaper-prototype.zip) and unzip it. This build dates from May 2026 and is older than the current source.
2. Quit Max and copy the `UselessTaper` folder into `~/Documents/Max 9/Packages/`.
3. Open Max, then open `useless_taper_ui_v0.maxpat` from File Browser → Packages → UselessTaper → patchers.

If something does not load, see the [prototype notes](dist/README_PROTOTYPE.txt).

## Shortcuts

| Key | Action |
| --- | --- |
| Space | Play / stop |
| Enter | Record on / off |
| ← / → | Shuttle backward / forward |
| Z + ← / → | Slow shuttle |
| Shift + ← / → | Jump by grid |
| Shift + ↑ / ↓ | Change speed by a semitone |
| S | Split |
| L | Lift |
| D | Drop |
| M | Merge drop |
| J | Join |
| Cmd + I | Import audio |

## How it works

- **C++ core** (`include/`, `src/useless_taper_core/`): the tape engine. It owns all behavior and does not depend on Max.
- **JavaScript reference engine** (`src/useless_taper_engine/`): a model of the same behavior, used to check the C++ core.
- **Max layer** (`max/`): the interface. It sends commands to the engine and draws the state it gets back.

## Build from source

Building the Max external needs CMake, a C++17 compiler and the Max SDK:

```sh
git clone --recursive https://github.com/Cycling74/max-sdk.git vendor/max-sdk
tools/build_max_external.sh
```

See [max/README.md](max/README.md) for details.

## Run the tests

Needs Node.js and a C++17 compiler:

```sh
tools/run_all_tests.sh
```

## Documentation

- [Roadmap](docs/04-projects/useless_taper_roadmap.md)
- [Engine spec](docs/04-projects/useless_taper_engine_spec.md)
- [Analog tape modules](docs/04-projects/useless_taper_analog_tape_modules.md)

## License

[MIT](LICENSE). Audio file support uses [miniaudio](https://miniaud.io) (public domain or MIT-0).

Not affiliated with Teenage Engineering, Ableton or Cycling '74.
