autowatch = 1;
outlets = 1;

mgraphics.init();
mgraphics.relative_coords = 0;
mgraphics.autofill = 0;

var playheadSample = 0;
var activeTrack = 0;
var selectedTakeId = 0;
var takeCount = 0;
var takes = [];

function transport(playhead, track, selected, playing, recording, direction, speed, count) {
  playheadSample = Number(playhead) || 0;
  activeTrack = Number(track) || 0;
  selectedTakeId = Number(selected) || 0;
  takeCount = Number(count) || 0;
  takes = [];
  mgraphics.redraw();
}

function take(id, tapeId, track, start, length, sourceId, sourceStart, sourceLength) {
  takes.push({
    id: Number(id) || 0,
    track: Number(track) || 0,
    start: Number(start) || 0,
    length: Math.max(0, Number(length) || 0)
  });
  mgraphics.redraw();
}

function snapshot_done() {
  mgraphics.redraw();
}

function loop() {}

function undo() {}

function clipboard() {}

function paint() {
  var rect = box.rect;
  var width = Math.max(1, rect[2] - rect[0]);
  var height = Math.max(1, rect[3] - rect[1]);
  var pad = 10;
  var labelWidth = 28;
  var laneGap = 6;
  var lanes = 4;
  var laneHeight = (height - pad * 2 - laneGap * (lanes - 1)) / lanes;
  var timelineX = pad + labelWidth;
  var timelineW = Math.max(1, width - timelineX - pad);
  var endSample = Math.max(48000, playheadSample + 48000);

  for (var i = 0; i < takes.length; i++) {
    endSample = Math.max(endSample, takes[i].start + takes[i].length);
  }

  mgraphics.set_source_rgba(0.08, 0.09, 0.1, 1);
  mgraphics.rectangle(0, 0, width, height);
  mgraphics.fill();

  for (var lane = 0; lane < lanes; lane++) {
    var y = pad + lane * (laneHeight + laneGap);
    mgraphics.set_source_rgba(lane === activeTrack ? 0.18 : 0.13, lane === activeTrack ? 0.2 : 0.14, lane === activeTrack ? 0.22 : 0.15, 1);
    mgraphics.rectangle(timelineX, y, timelineW, laneHeight);
    mgraphics.fill();

    mgraphics.set_source_rgba(0.68, 0.7, 0.72, 1);
    mgraphics.select_font_face("Arial");
    mgraphics.set_font_size(10);
    mgraphics.move_to(pad, y + laneHeight * 0.62);
    mgraphics.show_text("T" + (lane + 1));
  }

  for (var j = 0; j < takes.length; j++) {
    var item = takes[j];
    var tx = timelineX + (item.start / endSample) * timelineW;
    var tw = Math.max(2, (item.length / endSample) * timelineW);
    var ty = pad + item.track * (laneHeight + laneGap) + 4;
    var th = Math.max(2, laneHeight - 8);
    var selected = item.id === selectedTakeId;

    mgraphics.set_source_rgba(selected ? 0.95 : 0.34, selected ? 0.62 : 0.63, selected ? 0.22 : 0.82, 1);
    mgraphics.rectangle(tx, ty, tw, th);
    mgraphics.fill();

    mgraphics.set_source_rgba(selected ? 1 : 0.66, selected ? 0.86 : 0.8, selected ? 0.45 : 0.9, 1);
    mgraphics.rectangle(tx, ty, tw, th);
    mgraphics.stroke();
  }

  var px = timelineX + Math.min(1, Math.max(0, playheadSample / endSample)) * timelineW;
  mgraphics.set_source_rgba(1, 0.95, 0.72, 1);
  mgraphics.set_line_width(2);
  mgraphics.move_to(px, pad);
  mgraphics.line_to(px, height - pad);
  mgraphics.stroke();

  if (takes.length === 0) {
    mgraphics.set_source_rgba(0.55, 0.58, 0.6, 1);
    mgraphics.set_font_size(11);
    mgraphics.move_to(timelineX + 8, height - pad - 8);
    mgraphics.show_text("no takes");
  }
}

function onclick(x, y) {
  var hit = findTakeAt(x, y);
  if (hit > 0) {
    selectedTakeId = hit;
    mgraphics.redraw();
  }
}

function findTakeAt(x, y) {
  var rect = box.rect;
  var width = Math.max(1, rect[2] - rect[0]);
  var height = Math.max(1, rect[3] - rect[1]);
  var pad = 10;
  var labelWidth = 28;
  var laneGap = 6;
  var laneHeight = (height - pad * 2 - laneGap * 3) / 4;
  var timelineX = pad + labelWidth;
  var timelineW = Math.max(1, width - timelineX - pad);
  var endSample = Math.max(48000, playheadSample + 48000);

  for (var i = 0; i < takes.length; i++) {
    endSample = Math.max(endSample, takes[i].start + takes[i].length);
  }

  for (var j = takes.length - 1; j >= 0; j--) {
    var item = takes[j];
    var tx = timelineX + (item.start / endSample) * timelineW;
    var tw = Math.max(2, (item.length / endSample) * timelineW);
    var ty = pad + item.track * (laneHeight + laneGap) + 4;
    var th = Math.max(2, laneHeight - 8);
    if (x >= tx && x <= tx + tw && y >= ty && y <= ty + th) {
      return item.id;
    }
  }
  return 0;
}
