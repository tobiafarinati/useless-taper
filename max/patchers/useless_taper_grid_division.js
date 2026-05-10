autowatch = 1;
inlets = 1;
outlets = 2;

var allowed = [1, 2, 4, 8, 16, 32, 64];
var index = 4;

function snap(value) {
  var input = value;
  if (typeof input === "string" && input.indexOf("/") >= 0) {
    input = input.split("/").pop();
  }
  input = Math.max(1, Math.min(64, Math.round(Number(input) || 1)));
  for (var i = 0; i < allowed.length; i++) {
    if (input <= allowed[i]) {
      return allowed[i];
    }
  }
  return 64;
}

function indexOf(value) {
  var snapped = snap(value);
  for (var i = 0; i < allowed.length; i++) {
    if (allowed[i] === snapped) {
      return i;
    }
  }
  return 0;
}

function output() {
  var denominator = allowed[index];
  outlet(1, "set", "1/" + denominator);
  outlet(0, denominator);
}

function setDivision(value) {
  index = indexOf(value);
  output();
}

function bang() {
  index = (index + 1) % allowed.length;
  output();
}

function msg_int(value) {
  setDivision(value);
}

function msg_float(value) {
  setDivision(value);
}

function list() {
  if (arguments.length > 0) {
    setDivision(arguments[0]);
  }
}

function anything() {
  bang();
}
