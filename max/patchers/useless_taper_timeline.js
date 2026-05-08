autowatch = 1;
outlets = 1;

mgraphics.init();
mgraphics.relative_coords = 0;
mgraphics.autofill = 0;

var playheadSample = 0;
var activeTrack = 0;
var selectedTakeId = 0;
var takes = [];
var tapeLengthSamples = 48000 * 60;
var viewStartSample = 0;
var viewLengthSamples = 48000 * 10;
var viewEndSample = viewStartSample + viewLengthSamples;
var scrubDown = false;
var loopEnabled = false;
var loopStartSample = 0;
var loopEndSample = 0;
var loopDragActive = false;
var loopDragMode = "";
var loopDragStartSample = 0;
var loopDragBaseStart = 0;
var loopDragBaseEnd = 0;
var regionDragActive = false;
var regionDragPending = false;
var regionDragStartX = 0;
var regionDragStartSample = 0;
var regionDragLastDelta = 0;
var colors = {
  bg: [0.0, 0.0, 0.0, 1],
  panel: [0.08, 0.075, 0.065, 1],
  lane: [0.12, 0.105, 0.09, 1],
  laneActive: [0.18, 0.17, 0.15, 1],
  label: [0.78, 0.78, 0.70, 1],
  labelDim: [0.42, 0.46, 0.50, 1],
  cream: [0.80, 0.80, 0.72, 1],
  take: [0.27, 0.42, 0.58, 1],
  takeSelected: [0.94, 0.23, 0.13, 1],
  takeStroke: [0.52, 0.66, 0.78, 1],
  selectedStroke: [0.98, 0.36, 0.20, 1],
  loop: [0.58, 0.39, 0.19, 1],
  playhead: [0.82, 0.82, 0.76, 1]
};

function transport(playhead, track, selected, playing, recording, direction, speed, count) {
  playheadSample = Number(playhead) || 0;
  activeTrack = Number(track) || 0;
  selectedTakeId = Number(selected) || 0;
  takes = [];
  mgraphics.redraw();
}

function take(id, tapeId, track, start, length, sourceId, sourceStart, sourceLength, selected) {
  takes.push({
    id: Number(id) || 0,
    track: Number(track) || 0,
    start: Number(start) || 0,
    length: Math.max(0, Number(length) || 0),
    selected: Number(selected) !== 0
  });
  mgraphics.redraw();
}

function snapshot_done() {
  mgraphics.redraw();
}

function loop(enabled, start, end) {
  loopEnabled = Number(enabled) !== 0;
  loopStartSample = Math.max(0, Number(start) || 0);
  loopEndSample = Math.max(loopStartSample, Number(end) || 0);
  mgraphics.redraw();
}
function undo() {}
function clipboard() {}

function onclick(x, y) {
  var metrics = layoutMetrics();
  if (isLoopTogglePoint(x, y, metrics)) {
    toggleLoop();
    return;
  }

  if (isLoopPoint(x, y, metrics)) {
    startLoopDrag(x, metrics);
    return;
  }

  var takeId = takeAtPoint(x, y, metrics);
  if (takeId > 0) {
    selectedTakeId = takeId;
    for (var i = 0; i < takes.length; i++) {
      if (takes[i].id === takeId) {
        activeTrack = takes[i].track;
        break;
      }
    }
    outlet(0, "select_toggle", takeId);
    regionDragPending = true;
    regionDragActive = false;
    regionDragStartX = x;
    regionDragStartSample = sampleFromX(x, metrics);
    regionDragLastDelta = 0;
    mgraphics.redraw();
    return;
  }

  if (x >= metrics.pad && x < metrics.timelineX && y >= metrics.lanesY && y <= metrics.height - metrics.pad) {
    var lane = Math.floor((y - metrics.lanesY) / (metrics.laneHeight + metrics.laneGap));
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
    endRegionDrag();
    endLoopDrag();
    endScrub();
    return;
  }

  if (regionDragPending || regionDragActive) {
    updateRegionDrag(x, metrics);
    return;
  }

  if (loopDragActive) {
    updateLoopDrag(x, metrics);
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
  endRegionDrag();
  endLoopDrag();
  endScrub();
}

function onwheel(x, y, scrollx, scrolly) {
  var metrics = layoutMetrics();
  if (!isTimelineOrLoopPoint(x, y, metrics)) {
    return;
  }

  var sx = Number(scrollx) || 0;
  var sy = Number(scrolly) || 0;
  var absX = Math.abs(sx);
  var absY = Math.abs(sy);

  if (absX >= absY && absX > 0) {
    panView(-sx * viewLengthSamples * 0.07);
  } else if (absY > 0) {
    zoomView(x, metrics, Math.exp(-sy * 0.05));
  }

  mgraphics.redraw();
}

function endRegionDrag() {
  var wasActive = regionDragActive;
  regionDragActive = false;
  regionDragPending = false;
  regionDragLastDelta = 0;
  if (wasActive) {
    outlet(0, "slide_end");
  }
}

function endLoopDrag() {
  if (!loopDragActive) {
    return;
  }
  loopDragActive = false;
  loopDragMode = "";
  if (loopEndSample <= loopStartSample) {
    loopEnabled = false;
    outlet(0, "loop", 0, 0, 1);
  }
}

function endScrub() {
  if (!scrubDown) {
    return;
  }
  scrubDown = false;
  outlet(0, "scrub_end");
}

function isTimelinePoint(x, y, metrics) {
  return x >= metrics.timelineX && x <= metrics.timelineX + metrics.timelineW && y >= metrics.lanesY && y <= metrics.height - metrics.pad;
}

function isTimelineOrLoopPoint(x, y, metrics) {
  return x >= metrics.timelineX && x <= metrics.timelineX + metrics.timelineW && y >= metrics.pad && y <= metrics.height - metrics.pad;
}

function isLoopPoint(x, y, metrics) {
  return x >= metrics.timelineX && x <= metrics.timelineX + metrics.timelineW && y >= metrics.pad && y <= metrics.pad + metrics.loopBarHeight;
}

function isLoopTogglePoint(x, y, metrics) {
  return x >= metrics.pad && x < metrics.timelineX - 4 && y >= metrics.pad && y <= metrics.pad + metrics.loopBarHeight;
}

function toggleLoop() {
  if (loopEndSample <= loopStartSample) {
    loopStartSample = Math.max(0, Math.min(playheadSample, tapeLengthSamples - 1));
    loopEndSample = Math.max(loopStartSample + 1, Math.min(tapeLengthSamples, loopStartSample + 48000));
  }
  loopEnabled = !loopEnabled;
  outlet(0, "loop", loopEnabled ? 1 : 0, loopStartSample, loopEndSample);
  mgraphics.redraw();
}

function takeAtPoint(x, y, metrics) {
  for (var i = takes.length - 1; i >= 0; i--) {
    var rect = takeRect(takes[i], metrics);
    if (x >= rect.x && x <= rect.x + rect.w && y >= rect.y && y <= rect.y + rect.h) {
      return takes[i].id;
    }
  }
  return 0;
}

function seekFromX(x, metrics, scrub) {
  var sample = sampleFromX(x, metrics);
  playheadSample = sample;
  outlet(0, scrub ? "scrub" : "seek", sample);
  mgraphics.redraw();
}

function sampleFromX(x, metrics) {
  var ratio = Math.max(0, Math.min(1, (x - metrics.timelineX) / metrics.timelineW));
  return Math.round(viewStartSample + ratio * viewLengthSamples);
}

function updateLoopDrag(x, metrics) {
  var sample = sampleFromX(x, metrics);
  if (loopDragMode === "move") {
    var delta = sample - loopDragStartSample;
    var length = loopDragBaseEnd - loopDragBaseStart;
    loopStartSample = Math.max(0, Math.min(viewEndSample - length, loopDragBaseStart + delta));
    loopEndSample = loopStartSample + length;
  } else if (loopDragMode === "start") {
    loopStartSample = Math.max(0, Math.min(sample, loopDragBaseEnd - 1));
    loopEndSample = loopDragBaseEnd;
  } else if (loopDragMode === "end") {
    loopStartSample = loopDragBaseStart;
    loopEndSample = Math.min(viewEndSample, Math.max(sample, loopDragBaseStart + 1));
  } else {
    loopStartSample = Math.min(loopDragStartSample, sample);
    loopEndSample = Math.max(loopDragStartSample, sample);
  }
  if (loopEndSample <= loopStartSample) {
    loopEndSample = loopStartSample + 1;
  }
  loopEnabled = true;
  outlet(0, "loop", 1, loopStartSample, loopEndSample);
  mgraphics.redraw();
}

function startLoopDrag(x, metrics) {
  var sample = sampleFromX(x, metrics);
  var handle = Math.max(8, metrics.timelineW * 0.02);
  var startX = xFromSample(loopStartSample, metrics);
  var endX = xFromSample(loopEndSample, metrics);
  loopDragActive = true;
  loopDragStartSample = sample;
  loopDragBaseStart = loopStartSample;
  loopDragBaseEnd = loopEndSample;

  if (loopEndSample > loopStartSample && Math.abs(x - startX) <= handle) {
    loopDragMode = "start";
  } else if (loopEndSample > loopStartSample && Math.abs(x - endX) <= handle) {
    loopDragMode = "end";
  } else if (loopEndSample > loopStartSample && x > startX && x < endX) {
    loopDragMode = "move";
  } else {
    loopDragMode = "new";
    loopStartSample = sample;
    loopEndSample = Math.min(viewEndSample, sample + 1);
  }

  loopEnabled = true;
  outlet(0, "loop", 1, loopStartSample, loopEndSample);
  mgraphics.redraw();
}

function xFromSample(sample, metrics) {
  return metrics.timelineX + ((sample - viewStartSample) / viewLengthSamples) * metrics.timelineW;
}

function panView(deltaSamples) {
  viewStartSample = clampViewStart(Math.round(viewStartSample + deltaSamples));
  viewEndSample = viewStartSample + viewLengthSamples;
}

function zoomView(x, metrics, factor) {
  var before = sampleFromX(x, metrics);
  var ratio = Math.max(0, Math.min(1, (x - metrics.timelineX) / metrics.timelineW));
  viewLengthSamples = Math.round(Math.max(2048, Math.min(tapeLengthSamples, viewLengthSamples * factor)));
  viewStartSample = clampViewStart(Math.round(before - ratio * viewLengthSamples));
  viewEndSample = viewStartSample + viewLengthSamples;
}

function clampViewStart(start) {
  return Math.max(0, Math.min(Math.max(0, tapeLengthSamples - viewLengthSamples), start));
}

function updateRegionDrag(x, metrics) {
  if (Math.abs(x - regionDragStartX) < 3 && !regionDragActive) {
    return;
  }
  if (!regionDragActive) {
    outlet(0, "slide_begin");
  }
  regionDragActive = true;
  var delta = sampleFromX(x, metrics) - regionDragStartSample;
  if (delta !== regionDragLastDelta) {
    outlet(0, "slide", delta - regionDragLastDelta);
    regionDragLastDelta = delta;
  }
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
  viewEndSample = viewStartSample + viewLengthSamples;

  setColor(colors.bg);
  fillRoundedRect(0, 0, width, height, 8);

  setColor(colors.panel);
  fillRoundedRect(pad, pad, timelineX - pad - 4, metrics.loopBarHeight, 4);
  fillRoundedRect(timelineX, pad, timelineW, metrics.loopBarHeight, 4);

  setColor(loopEnabled ? colors.loop : colors.labelDim);
  var knobSize = metrics.loopBarHeight - 4;
  var knobX = loopEnabled ? timelineX - 8 - knobSize : pad + 2;
  fillRoundedRect(knobX, pad + 2, knobSize, knobSize, 3);

  if (loopEnabled && loopEndSample > loopStartSample) {
    var loopRect = clipRectToTimeline({
      x: xFromSample(loopStartSample, metrics),
      y: pad,
      w: ((loopEndSample - loopStartSample) / viewLengthSamples) * timelineW,
      h: metrics.loopBarHeight
    }, metrics);
    if (loopRect.w > 0) {
      setColor(colors.loop);
      fillRoundedRect(loopRect.x, loopRect.y, Math.max(2, loopRect.w), loopRect.h, 4);
    }
  }

  for (var lane = 0; lane < lanes; lane++) {
    var y = metrics.lanesY + lane * (laneHeight + laneGap);
    var isActive = lane === activeTrack;
    setColor(isActive ? colors.laneActive : colors.panel);
    fillRoundedRect(pad, y, timelineX - pad - 4, laneHeight, 6);

    setColor(isActive ? colors.laneActive : colors.lane);
    fillRoundedRect(timelineX, y, timelineW, laneHeight, 6);

    setColor(isActive ? colors.label : colors.labelDim);
    mgraphics.select_font_face("Arial");
    mgraphics.set_font_size(10);
    var label = "T" + (lane + 1);
    var labelWidth = mgraphics.text_measure(label)[0];
    mgraphics.move_to(pad + (timelineX - pad - 4 - labelWidth) * 0.5, y + laneHeight * 0.58);
    mgraphics.show_text(label);
  }

  for (var j = 0; j < takes.length; j++) {
    var item = takes[j];
    var rect = takeRect(item, metrics);
    var clipped = clipRectToTimeline(rect, metrics);
    if (clipped.w <= 0) {
      continue;
    }
    var selected = item.selected || item.id === selectedTakeId;

    setColor(selected ? colors.takeSelected : colors.take);
    fillRoundedRect(clipped.x, clipped.y, clipped.w, clipped.h, 5);

    setColor(selected ? colors.selectedStroke : colors.takeStroke);
    mgraphics.set_line_width(selected ? 2 : 1);
    strokeRoundedRect(clipped.x, clipped.y, clipped.w, clipped.h, 5);
  }

  if (loopEnabled && loopEndSample > loopStartSample) {
    var lineStartX = xFromSample(loopStartSample, metrics);
    var lineEndX = xFromSample(loopEndSample, metrics);
    drawDashedVertical(lineStartX, metrics.lanesY, height - pad, colors.loop);
    drawDashedVertical(lineEndX, metrics.lanesY, height - pad, colors.loop);
  }

  if (playheadSample >= viewStartSample && playheadSample <= viewEndSample) {
    var px = xFromSample(playheadSample, metrics);
    setColor(colors.playhead);
    mgraphics.set_line_width(2);
    mgraphics.move_to(px, pad);
    mgraphics.line_to(px, height - pad);
    mgraphics.stroke();
  }

}

function takeRect(item, metrics) {
  var timelineX = metrics.timelineX;
  var timelineW = metrics.timelineW;
  var laneHeight = metrics.laneHeight;
  var laneGap = metrics.laneGap;
  var startX = timelineX + ((item.start - viewStartSample) / viewLengthSamples) * timelineW;
  var endX = timelineX + ((item.start + item.length - viewStartSample) / viewLengthSamples) * timelineW;
  return {
    x: startX,
    y: metrics.lanesY + item.track * (laneHeight + laneGap) + 4,
    w: Math.max(2, endX - startX),
    h: Math.max(2, laneHeight - 8)
  };
}

function clipRectToTimeline(rect, metrics) {
  var minX = metrics.timelineX;
  var maxX = metrics.timelineX + metrics.timelineW;
  var x1 = Math.max(minX, rect.x);
  var x2 = Math.min(maxX, rect.x + rect.w);
  return {
    x: x1,
    y: rect.y,
    w: x2 - x1,
    h: rect.h
  };
}

function fillRoundedRect(x, y, w, h, r) {
  roundedRectPath(x, y, w, h, r);
  mgraphics.fill();
}

function strokeRoundedRect(x, y, w, h, r) {
  roundedRectPath(x, y, w, h, r);
  mgraphics.stroke();
}

function drawDashedVertical(x, y1, y2, color) {
  var metrics = layoutMetrics();
  if (x < metrics.timelineX || x > metrics.timelineX + metrics.timelineW) {
    return;
  }
  mgraphics.set_source_rgba(color[0], color[1], color[2], 0.75);
  mgraphics.set_line_width(1);
  for (var y = y1; y < y2; y += 8) {
    mgraphics.move_to(x, y);
    mgraphics.line_to(x, Math.min(y + 4, y2));
  }
  mgraphics.stroke();
}

function setColor(color) {
  mgraphics.set_source_rgba(color[0], color[1], color[2], color[3]);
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
  var loopBarHeight = 10;
  var loopGap = 8;
  var lanesY = pad + loopBarHeight + loopGap;
  var laneHeight = (height - lanesY - pad - laneGap * (lanes - 1)) / lanes;
  var timelineX = pad + labelWidth;
  return {
    width: width,
    height: height,
    pad: pad,
    loopBarHeight: loopBarHeight,
    lanesY: lanesY,
    laneGap: laneGap,
    lanes: lanes,
    laneHeight: laneHeight,
    timelineX: timelineX,
    timelineW: Math.max(1, width - timelineX - pad)
  };
}
