# Useless Taper Input Command Audit

Scope: Phase 2/3 audit for keyboard shortcuts and Max-facing UI commands. Keyboard intent routes through a small JS input-event/input-command representation. For stability, the Max host still emits the existing external messages; the Max external translates those messages to `ControlCommand` where possible. The generic `control_command` external message exists for future hosts, but the timeline does not depend on it yet.

## Keyboard Shortcut Commands

| Input | Input command | Current timeline output | C++ command path |
| --- | --- | --- | --- |
| Space | `transport.play_stop` | `play` / `stop` | Existing Max stop wrapper for record commit; otherwise `ControlCommandType::Play`/`Stop` aliases |
| Enter | `transport.record_toggle` | `record` | Existing Max record wrapper, because preview/capture lifecycle is still host-owned |
| R | `transport.reverse_toggle` | `reverse <0/1>` | `ControlCommandType::SetTransportDirection`; resample read direction when resample is active |
| Up/Down hold | `transport.speed_adjust` | `speed <absolute>` | `ControlCommandType::SetTransportSpeed`; resample read speed when resample is active |
| Shift Up/Down | `transport.speed_semitone` | `speed <absolute>` | `ControlCommandType::SetTransportSpeed`; semitone math still happens in the JS adapter |
| Left/Right hold | `navigation.keyboard_shuttle_begin` | `keyboard_shuttle <direction> <speed>` | `ControlCommandType::BeginKeyboardShuttle` |
| Left/Right release | `navigation.keyboard_shuttle_end` | `keyboard_shuttle_end` | `ControlCommandType::EndKeyboardShuttle` |
| Shift Left/Right | `navigation.grid_jump` | `jump_grid <direction> <division>` | `ControlCommandType::JumpByGridDivision` |
| 1..4 | `track.select` | `track <index>` | Existing Max track wrapper, because transfer/resample source selection is context-sensitive |
| 1..4 + M | `track.mute_toggle` | `track_mute <index> <state>` | `ControlCommandType::SetTrackMute` |
| 1..4 + S | `track.solo_toggle` | `track_solo <index> <state>` | `ControlCommandType::SetTrackSolo` |
| 1..4 + Left/Right | `track.pan_adjust` | `track_pan <index> <absolute>` | `ControlCommandType::SetTrackPan` |
| 1..4 + Up/Down | `track.level_adjust` | `track_level <index> <absolute>` | `ControlCommandType::SetTrackLevel` |
| S | `edit.split` | `split` | `ControlCommandType::Split` |
| Shift S | `edit.split_grid` | `split_grid <division>` | `ControlCommandType::GridCut` |
| L | `edit.lift` | `lift` | `ControlCommandType::Lift` |
| D | `edit.drop` | `drop` | `ControlCommandType::Drop` |
| M | `edit.merge_drop` | `merge_drop` | `ControlCommandType::MergeDrop` |
| J | `edit.join` | `join` | `ControlCommandType::Join` |
| N | `edit.normalize_region` | `normalize_region 1.0` | `ControlCommandType::NormalizeRegion` |
| Shift R | `edit.reverse_region` | `reverse_region` | `ControlCommandType::ReverseRegion` |
| Tab | `selection.toggle_region_under_playhead` | `toggle_region_under_playhead` | `ControlCommandType::ToggleRegionUnderPlayhead` |
| Cmd I | `host.import_dialog` | import dialog bang | Host/UI-only |
| B | `edit.bounce` | `bounce` | Direct C++ API, not yet a `ControlCommand` |

## Additional Max UI Command Aliases

These Max messages are not necessarily keyboard shortcuts, but now route through `ControlCommand` in the external when they do not need host lifecycle handling:

| Max message | C++ command path |
| --- | --- |
| `loop_toggle` | `ControlCommandType::ToggleLoop` |
| `loop <state> <start> <end>` | `ControlCommandType::SetLoop` |
| `gain_region <gain>` | `ControlCommandType::ApplyGainRegion` |
| `track_level <track> <level>` | `ControlCommandType::SetTrackLevel` |
| `track_pan <track> <pan>` | `ControlCommandType::SetTrackPan` |
| `track_mute <track> <state>` | `ControlCommandType::SetTrackMute` |
| `track_solo <track> <state>` | `ControlCommandType::SetTrackSolo` |
| `machine_play <A/B> <state>` | `ControlCommandType::SetMachinePlay` / `ControlCommandType::StopMachine` |
| `machine_seek <A/B> <sample>` | `ControlCommandType::SeekMachine`, with scrub monitor target still updated by the Max host wrapper |
| `machine_speed <A/B> <speed>` | `ControlCommandType::SetMachineSpeed` |
| `machine_direction <A/B> <direction>` | `ControlCommandType::SetMachineDirection` |
| `machine_reverse <A/B> <state>` | `ControlCommandType::SetMachineDirection` |
| `machine_loop <A/B> <state> <start> <end>` | `ControlCommandType::SetMachineLoop` |
| `machine_loop_toggle <A/B>` | `ControlCommandType::ToggleMachineLoop` |
| `dual <state>` | `ControlCommandType::SetDualMode` |
| `machine_sync <target> <source>` | `ControlCommandType::SyncMachine` |
| `machine_resync <target> <source>` | `ControlCommandType::ResyncMachine` |
| `machine_drift <target> <source> <offset_samples>` | `ControlCommandType::SetMachineDrift` |
| `machine_drift_ms <target> <source> <offset_ms>` | `ControlCommandType::SetMachineDrift`, with ms-to-samples conversion in the Max host wrapper |
| `machine_drift_clear` | `ControlCommandType::ClearMachineDrift` |
| `phase_enable <state>` | `ControlCommandType::SetLivePhaseEnabled` |
| `phase_assign <assignment>` | `ControlCommandType::SetLivePhaseAssignment` |
| `phase_waveform`, `phase_target`, `phase_value_a/b`, `phase_cycle_ms`, `phase_sync`, `phase_rate`, `phase_depth` | `ControlCommandType::SetLivePhase`, with symbol/ms conversion in the Max host wrapper |
| `seek <sample>` | `ControlCommandType::SeekPlayhead`; resample-active read-head seek still uses the resample API |
| `select <take_id>` | `ControlCommandType::SelectTake` |
| `select_toggle <take_id>` | `ControlCommandType::ToggleTakeSelection` |

## Remaining Direct API Commands

These are product actions but still need separate design before being forced into `ControlCommand`, because they carry host/runtime setup or richer gesture state:

- Bounce and resample transfer setup/commit/cancel.
- Loop edit begin/update/end and machine loop edit begin/update/end gestures.
- Slide begin/update/end.
- Take click/release gestures.
- File import/save/load dialogs and waveform request scheduling remain host-only adapter work.

## Guardrails

- Phase 2 and Phase 3 are complete for the current scope: command API coverage for discrete product actions, host-neutral input mapping, and Max-as-adapter routing.
- All Max keyboard/controller commands now enter the Max adapter through a single `handleMaxInputCommand(command)` dispatch. The input adapter no longer chooses per-command whether to send a legacy message or call a local UI helper.
- Timeline rendering remains `jsui`.
- No focus forcing was added.
- No new scheduler was added for UI sync.
- Existing continuous keyboard encoder `Task` remains scoped to keyboard hold behavior, not snapshot/control synchronization.
- `handleTimelineKey` and `onkeyup` are now Max-specific wrappers over `handleInputEvent`, so a standalone host or controller adapter can enter the same mapping path without reproducing Max key arguments.
- Host-neutral entrypoints now cover direct semantic commands, encoder movement, and track chord press/release. They still emit stable legacy Max messages in this patch, so the current Max patch remains the runtime adapter.
- Continuous speed, pan, level, and shuttle hold/release now route through `startInputContinuous` and `releaseInputContinuous`, including direction changes and opposing shuttle directions.
- The input adapter now accepts an explicit host callback interface through `configureInputAdapterHost`, and has a standalone headless test that loads it without the timeline.
- For Max runtime stability, the adapter and mixer helper code is currently inlined in `useless_taper_timeline.js` instead of loaded through `include()`. The separate adapter files remain as portable source/test targets until Max-safe module loading is verified manually.
