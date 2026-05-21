function toggleTrackMute(track) {
  var index = Math.max(0, Math.min(3, Math.floor(Number(track) || 0)));
  trackMixers[index].mute = !trackMixers[index].mute;
  syncMixerControls(index);
  outlet(0, "track_mute", index, trackMixers[index].mute ? 1 : 0);
}

function toggleTrackSolo(track) {
  var index = Math.max(0, Math.min(3, Math.floor(Number(track) || 0)));
  trackMixers[index].solo = !trackMixers[index].solo;
  syncMixerControls(index);
  outlet(0, "track_solo", index, trackMixers[index].solo ? 1 : 0);
}

function adjustTrackPan(track, direction) {
  adjustTrackPanByAmount(track, direction * 0.05);
}

function adjustTrackPanFine(track, direction) {
  adjustTrackPanByAmount(track, direction * 0.01);
}

function adjustTrackPanByAmount(track, amount) {
  var index = Math.max(0, Math.min(3, Math.floor(Number(track) || 0)));
  var next = Math.max(-1, Math.min(1, trackMixers[index].pan + amount));
  trackMixers[index].pan = next;
  syncMixerControls(index);
  outlet(0, "track_pan", index, next);
}

function adjustTrackLevel(track, direction) {
  adjustTrackLevelByAmount(track, direction * 0.05);
}

function adjustTrackLevelFine(track, direction) {
  adjustTrackLevelByAmount(track, direction * 0.01);
}

function adjustTrackLevelByAmount(track, amount) {
  var index = Math.max(0, Math.min(3, Math.floor(Number(track) || 0)));
  var next = Math.max(0, Math.min(2, trackMixers[index].level + amount));
  trackMixers[index].level = next;
  syncMixerControls(index);
  outlet(0, "track_level", index, next);
}

function syncMixerControls(track) {
  var index = Math.max(0, Math.min(3, Math.floor(Number(track) || 0)));
  var mixerState = trackMixers[index];
  var prefix = "t" + (index + 1);
  setPatcherControl(prefix + "_level", mixerState.level);
  setPatcherControl(prefix + "_pan", mixerState.pan);
  setPatcherControl("track" + (index + 1) + "-mute-toggle", mixerState.mute ? 1 : 0);
  setPatcherControl("track" + (index + 1) + "-mute-toggle-live", mixerState.mute ? 1 : 0);
  setPatcherControl("track" + (index + 1) + "-solo-toggle-live", mixerState.solo ? 1 : 0);
}
