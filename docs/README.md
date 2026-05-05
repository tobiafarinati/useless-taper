# Project Knowledge Base Index

AI-readable working knowledge is organized by scope. Load only the folders relevant to the current task.

## New Chat Startup

For a new AI chat, read this first:

```text
/Users/tobiafarinati/Desktop/rnbo_chat/PROJECT_STATE.md
```

Then read this index and only the project roadmap:

```text
docs/README.md
docs/04-projects/useless_taper_roadmap.md
```

Do not load the full RNBO, Move, Max for Live, template, or reference folders at startup. Load them only when the current task specifically needs that knowledge.

## Folder Map

```text
docs/
  01-rnbo/
    knowledge_base.md        general RNBO design/codegen rules
    object_reference.txt     larger RNBO object/codebox reference

  02-rnbo-move/
    knowledge_base.md        Ableton Move RNBO Takeover target rules

  03-max-for-live/
    knowledge_base.md        general Max for Live design rules

  04-projects/
    useless_taper_engine_spec.md
    useless_taper_roadmap.md
    useless_taper_cpp_max_implementation_plan.md
    useless_taper_reference_research.md
    useless_taper_reference_notes.md

  99-reference/
    ableton_move_complete_guide.txt
    ableton_move_manual.pdf

  archive/
    README.md                reserved for deprecated/speculative notes
```

## Loading Order

For continuing the current tape recorder project with minimal token usage:

```text
../PROJECT_STATE.md
README.md
04-projects/useless_taper_roadmap.md
```

For general RNBO devices:

```text
01-rnbo/knowledge_base.md
01-rnbo/object_reference.txt, only when deeper object details are needed
```

For Ableton Move RNBO devices:

```text
01-rnbo/knowledge_base.md
02-rnbo-move/knowledge_base.md
99-reference/*, only when hardware/user workflow details are needed
```

For Max for Live devices:

```text
03-max-for-live/knowledge_base.md
01-rnbo/knowledge_base.md, if the device uses RNBO or Gen as a portable DSP core
```

For the current tape recorder project:

```text
../PROJECT_STATE.md
04-projects/useless_taper_engine_spec.md
04-projects/useless_taper_roadmap.md
04-projects/useless_taper_cpp_max_implementation_plan.md
04-projects/useless_taper_reference_research.md, only when checking historical/source behavior
04-projects/useless_taper_reference_notes.md, only when checking compact reference behavior
03-max-for-live/knowledge_base.md, only when building the Max for Live wrapper/UI
01-rnbo/knowledge_base.md, only when comparing against old RNBO decisions
02-rnbo-move/knowledge_base.md, only when planning the later Move version
```

## Do Not Load By Default

These are useful references, but they are too large or too specific for default startup context:

```text
01-rnbo/object_reference.txt
99-reference/*
../rnbo.runner.content/*
../rnbo.move.templates/*
archive/*
```

Load them only for a concrete question, implementation detail, or verification task.

## Current Project Direction

Primary current project:

```text
Useless Taper
  Max UI / Live API / waveform wrapper
  C++ tape engine
  pure JS oracle/reference model
```

Secondary later target:

```text
Reduced hardware version, if later supported
  shorter tape memory
  hardware pad/encoder/LED interface
  no Live API dependency
```

## Source Quality Rules

- Prefer official Cycling '74 and Ableton documentation for facts.
- Prefer local official template patchers for Move hardware I/O.
- Treat reverse engineering notes as non-authoritative unless re-verified.
- Do not hardcode sample rate in DSP. Use `samplerate()`.
- Do not use Max for Live / Live API features inside RNBO code intended for Move.
- Keep project-specific design notes separate from general knowledge bases.

## Archive Policy

`docs/archive/` is reserved for old research that may be interesting but should not be loaded by default for code generation. Firmware-dependent, unsupported, or speculative approaches such as native Move OS injection, SPI hacking, Schwung workflows, and on-device AI codegen belong there or in `/Users/tobiafarinati/Desktop/move analysis/archive/`.
