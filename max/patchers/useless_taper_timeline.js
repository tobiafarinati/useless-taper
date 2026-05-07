autowatch = 1;
outlets = 1;

mgraphics.init();
mgraphics.relative_coords = 0;
mgraphics.autofill = 0;

var playheadSample = 0;
var activeTrack = 0;
var selectedTakeId = 0;
var takes = [];
var viewEndSample = 48000;
var scrubDown = false;

function transport(playhead, track, selected, playing, recording, direction, speed, count) {
  playheadSample = Number(playhead) || 0;
  activeTrack = Number(track) || 0;
  selectedTakeId = Number(selected) || 0;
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

function onclick(x, y) {
  var metrics = layoutMetrics();
  if (x >= metrics.pad && x < metrics.timelineX && y >= metrics.pad && y <= metrics.height - metrics.pad) {
    var lane = Math.floor((y - metrics.pad) / (metrics.laneHeight + metrics.laneGap));
    if (lane >= 0 && lane < 4) {
      activeTrack = lane;
      outlet(0, "track", lane);
      mgraphics.redraw();
    }
    return;
  }

  if (isTimelinePoint(x, y, metrics)) {
    scrubDown = true;
    seekFromX(x, metrics, true);
  }
}

function ondrag(x, y, button) {
  var metrics = layoutMetrics();
  if (button === 0) {
    endScrub();
    return;
  }

  if (isTimelinePoint(x, y, metrics)) {
    scrubDown = true;
    seekFromX(x, metrics, true);
  } else if (scrubDown) {
    endScrub();
  }
}

function onmouseup() {
  endScrub();
}

function endScrub() {
  if (!scrubDown) {
    return;
  }
  scrubDown = false;
  outlet(0, "scrub_end");
}

function isTimelinePoint(x, y, metrics) {
  return x >= metrics.timelineX && x <= metrics.timelineX + metrics.timelineW && y >= metrics.pad && y <= metrics.height - metrics.pad;
}

function seekFromX(x, metrics, scrub) {
  var ratio = Math.max(0, Math.min(1, (x - metrics.timelineX) / metrics.timelineW));
  var sample = Math.round(ratio * viewEndSample);
  playheadSample = sample;
  outlet(0, scrub ? "scrub" : "seek", sample);
  mgraphics.redraw();
}

function paint() {
  var metrics = layoutMetrics();
  var width = metrics.width;
  var height = metrics.height;
  var pad = metrics.pad;
  var laneGap = metrics.laneGap;
  var lanes = metrics.lanes;
  var laneHeight = metrics.laneHeight;
  var timelineX = metrics.timelineX;
  var timelineW = metrics.timelineW;
  var endSample = 48000;

  for (var i = 0; i < takes.length; i++) {
    endSample = Math.max(endSample, takes[i].start + takes[i].length);
  }
  endSample = Math.max(endSample, playheadSample);
  viewEndSample = endSample;

  mgraphics.set_source_rgba(0.08, 0.09, 0.1, 1);
  fillRoundedRect(0, 0, width, height, 8);

  for (var lane = 0; lane < lanes; lane++) {
    var y = pad + lane * (laneHeight + laneGap);
    var isActive = lane === activeTrack;
    mgraphics.set_source_rgba(isActive ? 0.3 : 0.16, isActive ? 0.34 : 0.17, isActive ? 0.38 : 0.18, 1);
    fillRoundedRect(pad, y, timelineX - pad - 4, laneHeight, 6);

    mgraphics.set_source_rgba(lane === activeTrack ? 0.18 : 0.13, lane === activeTrack ? 0.2 : 0.14, lane === activeTrack ? 0.22 : 0.15, 1);
    fillRoundedRect(timelineX, y, timelineW, laneHeight, 6);

    mgraphics.set_source_rgba(isActive ? 0.96 : 0.68, isActive ? 0.92 : 0.7, isActive ? 0.72 : 0.72, 1);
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
    fillRoundedRect(tx, ty, tw, th, 5);

    mgraphics.set_source_rgba(selected ? 1 : 0.66, selected ? 0.86 : 0.8, selected ? 0.45 : 0.9, 1);
    strokeRoundedRect(tx, ty, tw, th, 5);
  }

  var px = timelineX + Math.min(1, Math.max(0, playheadSample / endSample)) * timelineW;
  mgraphics.set_source_rgba(1, 0.95, 0.72, 1);
  mgraphics.set_line_width(2);
  mgraphics.move_to(px, pad);
  mgraphics.line_to(px, height - pad);
  mgraphics.stroke();
}

function fillRoundedRect(x, y, w, h, r) {
  roundedRectPath(x, y, w, h, r);
  mgraphics.fill();
}

function strokeRoundedRect(x, y, w, h, r) {
  roundedRectPath(x, y, w, h, r);
  mgraphics.stroke();
}

function roundedRectPath(x, y, w, h, r) {
  var radius = Math.max(0, Math.min(r, w * 0.5, h * 0.5));
  var c = radius * 0.55228475;
  mgraphics.new_path();
  mgraphics.move_to(x + radius, y);
  mgraphics.line_to(x + w - radius, y);
  mgraphics.curve_to(x + w - radius + c, y, x + w, y + radius - c, x + w, y + radius);
  mgraphics.line_to(x + w, y + h - radius);
  mgraphics.curve_to(x + w, y + h - radius + c, x + w - radius + c, y + h, x + w - radius, y + h);
  mgraphics.line_to(x + radius, y + h);
  mgraphics.curve_to(x + radius - c, y + h, x, y + h - radius + c, x, y + h - radius);
  mgraphics.line_to(x, y + radius);
  mgraphics.curve_to(x, y + radius - c, x + radius - c, y, x + radius, y);
  mgraphics.close_path();
}

function layoutMetrics() {
  var rect = box.rect;
  var width = Math.max(1, rect[2] - rect[0]);
  var height = Math.max(1, rect[3] - rect[1]);
  var pad = 10;
  var labelWidth = 34;
  var laneGap = 6;
  var lanes = 4;
  var laneHeight = (height - pad * 2 - laneGap * (lanes - 1)) / lanes;
  var timelineX = pad + labelWidth;
  return {
    width: width,
    height: height,
    pad: pad,
    laneGap: laneGap,
    lanes: lanes,
    laneHeight: laneHeight,
    timelineX: timelineX,
    timelineW: Math.max(1, width - timelineX - pad)
  };
}
