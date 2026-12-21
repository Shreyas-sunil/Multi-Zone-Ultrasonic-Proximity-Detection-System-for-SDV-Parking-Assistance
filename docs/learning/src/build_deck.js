const pptxgen = require("pptxgenjs");
const { applyTheme } = require("/mnt/skills/public/pptx/scripts/apply_theme.js");

const THEME = {
  name: "Parking Assist Study",
  headFontFace: "Cambria",
  bodyFontFace: "Calibri",
  colors: {
    dk1: "1B242B", lt1: "FFFFFF", dk2: "26343D", lt2: "EEF1F2",
    accent1: "F2A900", accent2: "2E7D5B", accent3: "E07A1F", accent4: "C62828",
    accent5: "3A6F8F", accent6: "7A8A94", hlink: "3A6F8F", folHlink: "7A8A94",
  },
};
const K = {
  ink: "1B242B", dark: "26343D", asphalt: "1F2B33", grey: "EEF1F2", mid: "7A8A94",
  amber: "F2A900", green: "2E7D5B", orange: "E07A1F", red: "C62828", steel: "3A6F8F",
  white: "FFFFFF", line: "C9D1D6", paleAmber: "FDF3D6", paleSteel: "E3ECF2",
};

const pres = new pptxgen();
pres.layout = "LAYOUT_16x9"; // 10 x 5.625
pres.theme = { headFontFace: THEME.headFontFace, bodyFontFace: THEME.bodyFontFace };
pres.title = "Parking assist from the ground up";
pres.author = "Shreyas S, Pradeep S C";

pres.defineSlideMaster({
  title: "TITLE_DARK",
  background: { color: K.asphalt },
  objects: [
    { placeholder: { options: { name: "title", type: "title", x: 0.6, y: 1.35, w: 8.8, h: 1.5, fontFace: "Cambria", fontSize: 38, bold: true, color: K.white, valign: "bottom", align: "left" }, text: "" } },
    { placeholder: { options: { name: "body", type: "body", x: 0.6, y: 3.0, w: 8.8, h: 1.2, fontFace: "Calibri", fontSize: 18, color: "D5DCE0", valign: "top", align: "left" }, text: "" } },
  ],
});
pres.defineSlideMaster({
  title: "DIVIDER",
  background: { color: K.asphalt },
  objects: [
    { placeholder: { options: { name: "body", type: "body", x: 0.6, y: 1.55, w: 8.8, h: 0.5, fontFace: "Calibri", fontSize: 18, bold: true, color: K.amber }, text: "" } },
    { placeholder: { options: { name: "title", type: "title", x: 0.6, y: 2.05, w: 8.8, h: 1.1, fontFace: "Cambria", fontSize: 36, bold: true, color: K.white, valign: "top", align: "left" }, text: "" } },
  ],
});
pres.defineSlideMaster({
  title: "CONTENT",
  background: { color: K.white },
  margin: [0.3, 0.5, 0.45, 0.5],
  objects: [
    { placeholder: { options: { name: "title", type: "title", x: 0.5, y: 0.25, w: 9.0, h: 0.7, fontFace: "Cambria", fontSize: 26, bold: true, color: K.ink, valign: "middle", margin: 0 }, text: "" } },
  ],
  slideNumber: { x: 9.1, y: 5.25, w: 0.5, h: 0.25, fontFace: "Calibri", fontSize: 10, color: K.mid, align: "right" },
});

let section = "";
function sec(t) { section = t; pres.addSection({ title: t }); }
function content(title, notes) {
  const s = pres.addSlide({ masterName: "CONTENT", sectionTitle: section });
  s.addText(title, { placeholder: "title" });
  if (notes) s.addNotes(notes);
  return s;
}
function divider(part, title, notes) {
  const s = pres.addSlide({ masterName: "DIVIDER", sectionTitle: section });
  s.addText(part, { placeholder: "body" });
  s.addText(title, { placeholder: "title" });
  // sonar arcs motif
  for (let i = 0; i < 3; i++) {
    const r = 0.9 + i * 0.7;
    s.addShape(pres.shapes.ARC, { x: 9.2 - r, y: 4.6 - r, w: r * 2, h: r * 2, angleRange: [180, 270], line: { color: K.amber, width: 2, transparency: 30 + i * 20 }, objectName: "echo arc " + (i + 1) });
  }
  if (notes) s.addNotes(notes);
  return s;
}
function T(s, text, o) {
  s.addText(text, Object.assign({ isTextBox: true, fontFace: "Calibri", fontSize: 14, color: K.ink, valign: "top", margin: 0 }, o));
}
function badge(s, n, x, y, d, fill, col) {
  s.addShape(pres.shapes.OVAL, { x, y, w: d, h: d, fill: { color: fill || K.amber }, line: { color: fill || K.amber }, objectName: "badge " + n });
  s.addText(String(n), { isTextBox: true, x, y, w: d, h: d, align: "center", valign: "middle", fontFace: "Calibri", fontSize: Math.round(d * 36), bold: true, color: col || K.ink, margin: 0 });
}
// numbered list with amber badges; items: string or [head, text]
function steps(s, items, x, y, w, rowH, fs) {
  fs = fs || 14;
  items.forEach((it, i) => {
    const yy = y + i * rowH;
    badge(s, i + 1, x, yy + 0.02, 0.3);
    const runs = Array.isArray(it)
      ? [{ text: it[0] + ": ", options: { bold: true } }, { text: it[1] }]
      : [{ text: it }];
    T(s, runs, { x: x + 0.42, y: yy, w: w - 0.42, h: rowH, fontSize: fs });
  });
}
function card(s, x, y, w, h, head, body, o) {
  o = o || {};
  s.addShape(pres.shapes.ROUNDED_RECTANGLE, { x, y, w, h, rectRadius: 0.08, fill: { color: o.fill || K.grey }, line: { color: o.fill || K.grey }, objectName: "card " + head });
  T(s, head, { x: x + 0.15, y: y + 0.12, w: w - 0.3, h: 0.35, fontSize: o.hs || 15, bold: true, color: o.hc || K.ink });
  T(s, body, { x: x + 0.15, y: y + 0.5, w: w - 0.3, h: h - 0.6, fontSize: o.bs || 13, color: o.bc || K.ink });
}
function box(s, x, y, w, h, text, o) {
  o = o || {};
  s.addShape(o.shape || pres.shapes.ROUNDED_RECTANGLE, { x, y, w, h, rectRadius: 0.06, fill: { color: o.fill || K.paleSteel }, line: { color: o.lc || o.fill || K.paleSteel, width: 1 }, objectName: "box " + String(text).slice(0, 20) });
  s.addText(text, { isTextBox: true, x, y, w, h, align: "center", valign: "middle", fontFace: "Calibri", fontSize: o.fs || 13, bold: !!o.b, color: o.c || K.ink, margin: 0.04 });
}
function arrow(s, x1, y1, x2, y2, col, dash) {
  const flipH = x2 < x1, flipV = y2 < y1;
  s.addShape(pres.shapes.LINE, { x: Math.min(x1, x2), y: Math.min(y1, y2), w: Math.abs(x2 - x1) || 0.001, h: Math.abs(y2 - y1) || 0.001, flipH, flipV, line: { color: col || K.mid, width: 1.5, endArrowType: "triangle", dashType: dash || "solid" } });
}
function stat(s, x, y, w, big, small, col) {
  T(s, big, { x, y, w, h: 0.75, fontFace: "Cambria", fontSize: 36, bold: true, color: col || K.ink });
  T(s, small, { x, y: y + 0.78, w, h: 0.7, fontSize: 13, color: K.dark });
}
function table(s, rows, o) {
  const hdr = rows[0].map(t => ({ text: t, options: { bold: true, color: K.white, fill: { color: K.dark } } }));
  const body = rows.slice(1).map((r, i) => r.map((t, j) => ({ text: t, options: { fill: { color: i % 2 ? K.white : K.grey }, bold: j === 0 && o.boldFirst } })));
  s.addTable([hdr].concat(body), Object.assign({ fontFace: "Calibri", fontSize: 12, color: K.ink, border: { type: "solid", pt: 0.5, color: K.line }, valign: "middle", margin: [3, 5, 3, 5] }, o));
}
function src(s, text) {
  T(s, text, { x: 0.5, y: 5.22, w: 8.4, h: 0.25, fontSize: 9, color: K.mid, italic: true });
}

// =============== TITLE
sec("Start");
{
  const s = pres.addSlide({ masterName: "TITLE_DARK", sectionTitle: section });
  s.addText("Parking assist from the ground up", { placeholder: "title" });
  s.addText("A study deck for Sam: the six-zone ultrasonic parking assist on the STM32F407 Discovery, from first principles to the research idea", { placeholder: "body" });
  T(s, "Shreyas S  |  Pradeep S C   ·   MVE213IA Advanced Embedded System Design, RVCE", { x: 0.6, y: 4.65, w: 8.8, h: 0.35, fontSize: 13, color: "AEB9C0" });
  for (let i = 0; i < 4; i++) {
    const r = 0.5 + i * 0.45;
    s.addShape(pres.shapes.ARC, { x: 9.6 - r, y: 0.6 - r, w: r * 2, h: r * 2, angleRange: [90, 180], line: { color: K.amber, width: 2, transparency: 20 + i * 18 }, objectName: "echo arc " + i });
  }
  s.addNotes("Sam, this deck follows the final 8-page PBL report (STM32F407 Discovery, six HC-SR04 zone sensors plus one test sensor, DS18B20, buzzer). Read the slides first for the idea, then the speaker notes for the deeper explanation and the numbers to quote to your guide.");
}
{
  const s = content("Sam, here is the route through this deck",
    "Work through the parts in order. Each part only uses ideas from the parts before it. If your guide asks something, the glossary and the question slides at the end give short answers you can say aloud.");
  const parts = [
    ["Part 1", "The problem", "What parking sensors do in a real car and what this project must achieve"],
    ["Part 2", "Sound and the HC-SR04", "Ultrasound, time of flight, temperature, the module's range and limits"],
    ["Part 3", "The STM32F407 board", "What STM32 is, why the F407 fits, timers and input capture"],
    ["Part 4", "CAN, and why it was dropped", "What CAN is, where it sits in a car, what replaced it here"],
    ["Part 5", "How the system works", "Hardware, zones, scan cycle, state machines, the algorithm"],
    ["Part 6", "Research idea and defence", "The journal claim, the test plan, glossary, guide questions"],
  ];
  parts.forEach((p, i) => {
    const col = i % 3, row = Math.floor(i / 3);
    const x = 0.5 + col * 3.05, y = 1.2 + row * 2.0;
    s.addShape(pres.shapes.ROUNDED_RECTANGLE, { x, y, w: 2.85, h: 1.8, rectRadius: 0.08, fill: { color: K.grey }, line: { color: K.grey }, objectName: "part card " + (i + 1) });
    badge(s, i + 1, x + 0.15, y + 0.15, 0.4);
    T(s, p[1], { x: x + 0.65, y: y + 0.15, w: 2.1, h: 0.45, fontSize: 15, bold: true, valign: "middle" });
    T(s, p[2], { x: x + 0.15, y: y + 0.7, w: 2.55, h: 1.0, fontSize: 13, color: K.dark });
  });
}

// =============== PART 1
sec("Part 1: The problem");
divider("Part 1", "The problem", "Start here: what a parking sensor system is for, and what makes this project harder than wiring up six sensors.");
{
  const s = content("Why cars have parking sensors",
    "AIS-145 is the Indian standard that made reverse parking alert compulsory on new cars from July 2019. Its test uses two zones behind the bumper, 0.6 m and 1.0 m, and needs at least 87 % coverage. ISO 17386:2023 is the international standard for low-speed manoeuvring aids and describes the test procedures. Production sensors use 43 to 60 kHz; the HC-SR04 uses a fixed 40 kHz.");
  steps(s, [
    ["Blind area", "kerbs, bollards and low walls just behind the bumper are out of the driver's sight"],
    ["Echo timing", "each sensor sends a short 40 to 60 kHz burst and times the echo"],
    ["Warning", "the chime beeps faster as the gap shrinks and turns continuous at about 0.30 m"],
    ["Law in India", "reverse parking alert is compulsory on new cars since July 2019 (AIS-145); ISO 17386 sets the tests"],
  ], 0.5, 1.25, 5.2, 0.9);
  // car top view
  const cx = 6.6, cy = 1.3;
  s.addShape(pres.shapes.ROUNDED_RECTANGLE, { x: cx + 0.55, y: cy, w: 1.5, h: 2.4, rectRadius: 0.25, fill: { color: K.dark }, line: { color: K.dark }, objectName: "car body" });
  T(s, "car", { x: cx + 0.55, y: cy + 1.0, w: 1.5, h: 0.3, align: "center", color: K.white, fontSize: 12 });
  [[K.green, 1.2], [K.amber, 0.9], [K.orange, 0.62], [K.red, 0.36]].forEach(([c, r], i) => {
    s.addShape(pres.shapes.ARC, { x: cx + 1.3 - r * 1.3, y: cy + 2.4 - r, w: r * 2.6, h: r * 2, angleRange: [20, 160], line: { color: c, width: 3 }, objectName: "zone arc " + i });
  });
  T(s, "rear warning zones", { x: cx, y: cy + 3.7, w: 2.6, h: 0.3, align: "center", fontSize: 12, color: K.mid });
  src(s, "Sources: AIS-145 (ARAI); ISO 17386:2023; report Sec. 1");
}
{
  const s = content("What a real car has, and what this project builds",
    "Table 1 of the report. The point for the guide: every block of a production system has a matching block here, even if it is simpler. ASIL B is an automotive safety level from ISO 26262; the prototype does not claim any ASIL.");
  table(s, [
    ["Function", "Production vehicle", "This prototype"],
    ["Sensor", "Sealed transducer with its own chip, 43 to 60 kHz, coded bursts", "HC-SR04, fixed 40 kHz, echo time only"],
    ["Park-assist ECU", "Dedicated controller, up to ASIL B", "STM32F407 Discovery with FreeRTOS"],
    ["Activation", "Reverse gear signal from the vehicle", "Board user button acts as reverse gear"],
    ["Driver warning", "Faster beeps, continuous tone at about 0.30 m", "Buzzer with four stages; on-board LEDs"],
    ["Self-check", "Start-up test, fault tone, blocked-sensor message", "Start-up test, 3 s fault tone, blocked-sensor check"],
  ], { x: 0.5, y: 1.2, w: 9.0, colW: [1.8, 3.6, 3.6], fontSize: 13, boldFirst: true });
  T(s, "ECU = electronic control unit, a small computer in the car that owns one job.", { x: 0.5, y: 4.6, w: 9, h: 0.35, fontSize: 13, color: K.dark, italic: true });
  src(s, "Source: report Table 1; Bosch USS Gen 6 fact sheet; Škoda and Volvo owner information");
}
{
  const s = content("The problem in one slide",
    "Firing one sensor at a time is safe but slow: the HC-SR04 datasheet suggests at least 60 ms between measurements, so six sensors take 360 ms. At 5 km/h (1.39 m/s) the car moves 0.5 m in that time. Firing all together is fast but each sensor can hear the others, and a parked car next to you may be firing its own sensors at a similar frequency.");
  card(s, 0.5, 1.2, 4.3, 1.5, "Fire one after another", "6 sensors × 60 ms = 360 ms per round. At 5 km/h the car moves 0.5 m before every zone is updated.", { fill: K.paleSteel });
  card(s, 5.2, 1.2, 4.3, 1.5, "Fire all together", "Fast, but one sensor hears another sensor's burst, or a nearby car's, and reports a wrong distance.", { fill: K.paleAmber });
  T(s, "Goal", { x: 0.5, y: 3.0, w: 2, h: 0.3, bold: true, fontSize: 15 });
  T(s, "A six-zone park-assist ECU on an STM32F407 with unmodified HC-SR04 sensors that switches on in reverse, updates each zone at least 6 times a second, warns in four stages, keeps false warnings below 1 % with another car's sensor active, remembers a low kerb after it leaves the beam, flags faulty or blocked sensors, and accepts new thresholds without reflashing.", { x: 0.5, y: 3.35, w: 9.0, h: 1.4, fontSize: 15 });
}

// =============== PART 2
sec("Part 2: Sound and the HC-SR04");
divider("Part 2", "Sound and the HC-SR04", "Everything in the project rests on one formula: distance equals speed of sound times echo time, divided by two.");
{
  const s = content("Ultrasound: sound too high to hear",
    "Wavelength = speed / frequency = 343 / 40,000 = 8.6 mm. Short wavelength means the sound reflects well from objects a few centimetres across and can be squeezed into a fairly narrow beam by a small transducer. Higher frequencies are absorbed faster by air, so range falls as frequency rises; car sensors sit around 43 to 60 kHz as a balance.");
  stat(s, 0.5, 1.2, 2.8, "20 kHz", "upper limit of human hearing; ultrasound is above it");
  stat(s, 3.6, 1.2, 2.8, "40 kHz", "the HC-SR04's fixed frequency", K.steel);
  stat(s, 6.7, 1.2, 2.8, "8.6 mm", "wavelength at 40 kHz in air at 20 °C", K.orange);
  steps(s, [
    "Silent to people, so the sensors can run all the time",
    "Short wavelength reflects off small objects like a 75 mm pole",
    "Cheap piezo discs both send and receive the sound",
    "Air absorbs higher frequencies faster, which limits range",
  ], 0.5, 3.0, 9.0, 0.5);
}
{
  const s = content("Time of flight: distance from an echo",
    "The sensor measures the time from sending the burst to hearing the echo. Sound travels to the obstacle and back, so the one-way distance is half of speed × time. The HC-SR04 datasheet gives the shortcut: echo time in microseconds divided by 58 gives centimetres (58 µs is the round trip for 1 cm at about 343 m/s).");
  // diagram
  box(s, 0.5, 1.5, 1.0, 1.2, "sensor", { fill: K.dark, c: K.white, b: true });
  s.addShape(pres.shapes.RECTANGLE, { x: 4.6, y: 1.2, w: 0.25, h: 1.8, fill: { color: K.mid }, line: { color: K.mid }, objectName: "wall" });
  T(s, "wall", { x: 4.4, y: 3.05, w: 0.7, h: 0.3, align: "center", fontSize: 12, color: K.mid });
  arrow(s, 1.6, 1.85, 4.5, 1.85, K.amber);
  arrow(s, 4.5, 2.35, 1.6, 2.35, K.steel);
  T(s, "burst goes out", { x: 2.0, y: 1.5, w: 2.2, h: 0.3, fontSize: 12, align: "center" });
  T(s, "echo comes back", { x: 2.0, y: 2.45, w: 2.2, h: 0.3, fontSize: 12, align: "center" });
  T(s, "d = c · t / 2", { x: 5.4, y: 1.3, w: 4.1, h: 0.7, fontFace: "Cambria", fontSize: 34, bold: true, color: K.ink });
  T(s, [
    { text: "d", options: { bold: true } }, { text: " distance to obstacle (m)", options: { breakLine: true } },
    { text: "c", options: { bold: true } }, { text: " speed of sound (m/s)", options: { breakLine: true } },
    { text: "t", options: { bold: true } }, { text: " echo time, out and back (s)" },
  ], { x: 5.4, y: 2.1, w: 4.1, h: 1.0, fontSize: 14 });
  s.addShape(pres.shapes.ROUNDED_RECTANGLE, { x: 0.5, y: 3.65, w: 9.0, h: 1.3, rectRadius: 0.08, fill: { color: K.paleAmber }, line: { color: K.paleAmber }, objectName: "worked example" });
  T(s, "Worked example", { x: 0.7, y: 3.75, w: 3, h: 0.3, bold: true, fontSize: 15 });
  T(s, "Echo time t = 5.83 ms, c = 343 m/s at 20 °C.  d = 343 × 0.00583 / 2 = 1.00 m.  Divide by 2 because the sound travels there and back. Shortcut from the datasheet: 5830 µs / 58 = 100 cm.", { x: 0.7, y: 4.1, w: 8.6, h: 0.8, fontSize: 14 });
}
{
  const s = content("Temperature changes the speed of sound",
    "c(T) = 331.3 + 0.606·T, with T in °C. Between 10 °C and 45 °C the speed changes from 337.4 to 358.6 m/s, which is 6.3 %. If the firmware assumed 20 °C (343.4 m/s) on a 45 °C afternoon, a wall truly at 1.00 m would read 343.4/358.6 = 0.958 m, about 4 cm short. That is why the DS18B20 is in the parts list and why R2 (±2 cm to 1 m) covers 15 to 40 °C.");
  const temps = [0, 5, 10, 15, 20, 25, 30, 35, 40, 45, 50];
  s.addChart(pres.charts.LINE, [{ name: "Speed of sound", labels: temps.map(String), values: temps.map(t => +(331.3 + 0.606 * t).toFixed(1)) }], {
    x: 0.4, y: 1.1, w: 5.2, h: 3.9, showTitle: true, title: "Speed of sound (m/s) vs air temperature (°C)", titleFontSize: 12, titleFontFace: "+mn-lt", titleColor: "1B242B",
    chartColors: ["E07A1F"], lineSize: 3, lineDataSymbol: "circle", lineDataSymbolSize: 6, showLegend: false,
    catAxisLabelColor: "26343D", valAxisLabelColor: "26343D", catAxisLabelFontFace: "+mn-lt", valAxisLabelFontFace: "+mn-lt", catAxisLabelFontSize: 11, valAxisLabelFontSize: 11,
    valAxisMinVal: 325, valAxisMaxVal: 365, valGridLine: { color: "E3E7EA", size: 0.5 }, catGridLine: { style: "none" },
  });
  T(s, "c(T) = 331.3 + 0.606·T", { x: 5.9, y: 1.2, w: 3.6, h: 0.5, fontFace: "Cambria", fontSize: 22, bold: true });
  steps(s, [
    ["10 °C to 45 °C", "speed changes by 6.3 %"],
    ["Error if ignored", "assume 20 °C on a 45 °C day and 1.00 m reads 0.958 m"],
    ["Fix", "a DS18B20 reads air temperature and the firmware uses c(T)"],
  ], 5.9, 1.95, 3.6, 0.95);
}
{
  const s = content("Meet the HC-SR04 (your \"HRC\" module)",
    "Sam, the module you called HRC is the HC-SR04. It has two silver cans: one transmits (T), one receives (R). It needs 5 V. The numbers on the right are from the ElecFreaks datasheet. The 4 m maximum is for a large flat target in good conditions; this project only relies on it out to 1.60 m (requirement R1).");
  // module drawing
  s.addShape(pres.shapes.ROUNDED_RECTANGLE, { x: 0.6, y: 1.5, w: 3.6, h: 1.8, rectRadius: 0.08, fill: { color: K.steel }, line: { color: K.steel }, objectName: "module pcb" });
  [1.0, 2.75].forEach((x, i) => {
    s.addShape(pres.shapes.OVAL, { x, y: 1.75, w: 1.05, h: 1.05, fill: { color: "D9DEE2" }, line: { color: "AEB9C0", width: 2 }, objectName: "transducer " + i });
    T(s, i ? "R" : "T", { x, y: 1.75, w: 1.05, h: 1.05, align: "center", valign: "middle", fontSize: 18, bold: true, color: K.dark });
  });
  ["VCC", "Trig", "Echo", "GND"].forEach((p, i) => {
    s.addShape(pres.shapes.RECTANGLE, { x: 1.55 + i * 0.5, y: 3.3, w: 0.08, h: 0.35, fill: { color: K.mid }, line: { color: K.mid }, objectName: "pin " + p });
    T(s, p, { x: 1.3 + i * 0.5, y: 3.7, w: 0.6, h: 0.3, align: "center", fontSize: 11 });
  });
  T(s, "T sends the burst, R hears the echo", { x: 0.6, y: 4.1, w: 3.6, h: 0.3, align: "center", fontSize: 12, color: K.mid });
  table(s, [
    ["Property", "Value"],
    ["Supply", "5 V DC, about 15 mA working"],
    ["Frequency", "40 kHz, fixed"],
    ["Range (datasheet)", "2 cm to 4 m"],
    ["Range used here", "0.20 m to 1.60 m"],
    ["Measuring angle", "about 15°"],
    ["Trigger input", "10 µs high pulse"],
    ["Echo output", "high for the round-trip time"],
  ], { x: 4.7, y: 1.2, w: 4.8, colW: [1.9, 2.9], fontSize: 13, boldFirst: true });
  src(s, "Source: ElecFreaks HC-SR04 datasheet; report Table 2 (R1)");
}
{
  const s = content("How one HC-SR04 measurement works",
    "Inside the module a small chip does the analogue work. The microcontroller only sees two digital lines. The width of the Echo pulse is the whole measurement. When no echo returns, many HC-SR04 boards hold Echo high for about 38 ms before giving up, which is why each firing needs a 40 ms listening window.");
  const x0 = 1.6, y0 = 1.3;
  const lab = ["Trig", "Burst", "Echo"];
  lab.forEach((l, i) => T(s, l, { x: 0.5, y: y0 + i * 0.8, w: 1.0, h: 0.5, valign: "middle", bold: true, fontSize: 14 }));
  // baselines
  for (let i = 0; i < 3; i++) s.addShape(pres.shapes.LINE, { x: x0, y: y0 + 0.45 + i * 0.8, w: 7.8, h: 0, line: { color: K.line, width: 1 } });
  s.addShape(pres.shapes.RECTANGLE, { x: x0 + 0.2, y: y0 + 0.1, w: 0.25, h: 0.35, fill: { color: K.amber }, line: { color: K.amber }, objectName: "trig pulse" });
  T(s, "10 µs", { x: x0 + 0.5, y: y0 + 0.08, w: 0.8, h: 0.3, fontSize: 12 });
  for (let k = 0; k < 8; k++) s.addShape(pres.shapes.RECTANGLE, { x: x0 + 0.55 + k * 0.1, y: y0 + 0.9, w: 0.05, h: 0.35, fill: { color: K.steel }, line: { color: K.steel }, objectName: "burst " + k });
  T(s, "8 cycles at 40 kHz", { x: x0 + 1.5, y: y0 + 0.88, w: 2, h: 0.3, fontSize: 12 });
  s.addShape(pres.shapes.RECTANGLE, { x: x0 + 1.4, y: y0 + 1.7, w: 4.2, h: 0.35, fill: { color: K.green }, line: { color: K.green }, objectName: "echo pulse" });
  T(s, "high time = t (round trip)", { x: x0 + 1.4, y: y0 + 1.7, w: 4.2, h: 0.35, align: "center", valign: "middle", fontSize: 12, color: K.white, bold: true });
  steps(s, [
    "The STM32 drives Trig high for 10 µs",
    "The module sends 8 cycles of 40 kHz sound",
    "Echo goes high and drops when the echo is heard",
    "Distance in cm = high time in µs / 58; wait about 60 ms before the next firing",
  ], 0.5, 3.75, 9.0, 0.36, 14);
  src(s, "Source: ElecFreaks HC-SR04 datasheet; report Sec. 3.2");
}
{
  const s = content("Range: what the numbers mean",
    "The bar is to scale up to 4 m. Below 2 cm the sensor is still ringing from its own burst and cannot hear an echo (the blind zone). The project's zones start at 1.60 m, so the useful part of the range is short compared with the datasheet figure, which leaves margin for weak echoes from thin poles.");
  const x0 = 0.6, W = 8.8, y = 1.6, sc = W / 4.0;
  s.addShape(pres.shapes.RECTANGLE, { x: x0, y, w: W, h: 0.5, fill: { color: K.grey }, line: { color: K.line }, objectName: "range bar" });
  s.addShape(pres.shapes.RECTANGLE, { x: x0 + 0.2 * sc, y, w: 1.4 * sc, h: 0.5, fill: { color: K.green }, line: { color: K.green }, objectName: "used range" });
  s.addShape(pres.shapes.RECTANGLE, { x: x0, y, w: 0.02 * sc + 0.03, h: 0.5, fill: { color: K.red }, line: { color: K.red }, objectName: "blind zone" });
  [0, 1, 2, 3, 4].forEach(m => T(s, m + " m", { x: x0 + m * sc - 0.3, y: y + 0.55, w: 0.6, h: 0.3, align: "center", fontSize: 12, color: K.mid }));
  T(s, "used: 0.20 to 1.60 m", { x: x0 + 0.2 * sc, y, w: 1.4 * sc, h: 0.5, align: "center", valign: "middle", fontSize: 13, bold: true, color: K.white });
  T(s, "datasheet maximum 4 m (large flat target)", { x: x0 + 1.7 * sc, y, w: 2.2 * sc, h: 0.5, align: "center", valign: "middle", fontSize: 13, color: K.dark });
  card(s, 0.6, 2.75, 2.75, 2.2, "Blind zone", "Under 2 cm the receiver still hears the outgoing burst, so nothing closer can be measured.", { fill: K.paleAmber });
  card(s, 3.62, 2.75, 2.75, 2.2, "Project range", "Zones begin at 1.60 m (rear) and 1.20 m (front). R1 asks for a 75 mm pole from 0.20 to 1.60 m.", { fill: K.paleSteel });
  card(s, 6.64, 2.75, 2.76, 2.2, "Resolution", "Timer ticks of 1 µs are 0.17 mm. Real accuracy is set by temperature and the target, so R2 asks for ±2 cm to 1 m.");
}
{
  const s = content("HC-SR04 limits and the project's answers",
    "Know these well: the guide will test whether you understand what a cheap sensor cannot do. Each limit has a matching answer in the design. The 1.3 m figure comes from the report: a 0.15 m kerb leaves the beam of a sensor mounted 0.50 m high at about 1.3 m.");
  const L = [
    ["Narrow cone", "About 15°. A 0.15 m kerb drops out of the beam at about 1.3 m.", "Obstacle memory"],
    ["No identity", "It cannot tell its own echo from another sensor's burst.", "Random delays + firing-delay check"],
    ["Slow when idle", "Echo stays high about 38 ms if nothing returns.", "40 ms window, two sensors per slot"],
    ["Soft or angled targets", "Cloth absorbs; an angled wall reflects sound away.", "Confirm over 3 readings, test scenes"],
    ["5 V echo line", "The STM32 runs at 3.3 V.", "Resistor divider on each echo line"],
    ["Not sealed", "Mud or tape blocks it; rain gets in.", "Blocked-sensor check"],
  ];
  L.forEach((l, i) => {
    const col = i % 3, row = Math.floor(i / 3);
    const x = 0.5 + col * 3.05, y = 1.15 + row * 2.0;
    s.addShape(pres.shapes.ROUNDED_RECTANGLE, { x, y, w: 2.85, h: 1.85, rectRadius: 0.08, fill: { color: K.grey }, line: { color: K.grey }, objectName: "limit " + l[0] });
    T(s, l[0], { x: x + 0.15, y: y + 0.1, w: 2.55, h: 0.3, bold: true, fontSize: 15 });
    T(s, l[1], { x: x + 0.15, y: y + 0.45, w: 2.55, h: 0.8, fontSize: 13 });
    T(s, [{ text: "Answer: ", options: { bold: true, color: K.green } }, { text: l[2] }], { x: x + 0.15, y: y + 1.3, w: 2.55, h: 0.5, fontSize: 13 });
  });
}
{
  const s = content("Crosstalk: when one sensor hears another",
    "Crosstalk is the general name for one channel picking up another channel's signal. Here: sensor B listens while sensor A's burst bounces off the wall and arrives at B. B thinks the echo is its own and reports a distance that depends on when A fired, not where the wall is. A car parked alongside, with its own 40 kHz sensors, causes the same problem. In the tests a seventh HC-SR04, fired on its own random timer and pointed at the bumper, plays that other car.");
  // bumper
  s.addShape(pres.shapes.RECTANGLE, { x: 0.6, y: 4.2, w: 4.6, h: 0.25, fill: { color: K.dark }, line: { color: K.dark }, objectName: "bumper" });
  box(s, 1.2, 3.75, 0.8, 0.4, "A", { fill: K.amber, b: true });
  box(s, 3.6, 3.75, 0.8, 0.4, "B", { fill: K.steel, c: K.white, b: true });
  s.addShape(pres.shapes.RECTANGLE, { x: 0.6, y: 1.2, w: 4.6, h: 0.22, fill: { color: K.mid }, line: { color: K.mid }, objectName: "wall" });
  T(s, "wall", { x: 0.6, y: 0.95, w: 1, h: 0.25, fontSize: 11, color: K.mid });
  arrow(s, 1.6, 3.7, 2.7, 1.5, K.amber);
  arrow(s, 2.7, 1.5, 4.0, 3.7, K.red, "dash");
  T(s, "A's burst", { x: 1.0, y: 2.4, w: 1.2, h: 0.3, fontSize: 12 });
  T(s, "heard by B", { x: 3.5, y: 2.4, w: 1.4, h: 0.3, fontSize: 12, color: K.red });
  steps(s, [
    ["Same frequency", "every HC-SR04 uses 40 kHz, so B cannot tell A's burst from its own"],
    ["Wrong reading", "B reports a distance set by A's timing, not by the wall"],
    ["Other cars", "a neighbouring car's sensors do the same thing in a crowded car park"],
    ["In the tests", "a seventh HC-SR04 on its own random timer plays the other car"],
  ], 5.6, 1.2, 3.9, 0.95, 14);
}

// =============== PART 3
sec("Part 3: The STM32F407 board");
divider("Part 3", "The STM32F407 board", "What a microcontroller is, how to read the part number, and why this board suits the project.");
{
  const s = content("What a microcontroller is, and what STM32 means",
    "A microcontroller (MCU) is a processor, flash memory for the program, RAM, and hardware blocks called peripherals (timers, serial ports, converters) on one chip. It runs one program from power-up and reacts within microseconds. STM32 is STMicroelectronics' family of 32-bit MCUs built on Arm Cortex-M processor cores. Decoding STM32F407VGT6: F4 series with a Cortex-M4 core, 07 line, V = 100 pins, G = 1 MB flash, T = LQFP package, 6 = -40 to 85 °C.");
  T(s, [
    { text: "Microcontroller: ", options: { bold: true } }, { text: "processor + program flash + RAM + peripherals on one chip. It runs one program from power-up and reacts in microseconds.", options: { breakLine: true } },
    { text: " ", options: { breakLine: true } },
    { text: "STM32: ", options: { bold: true } }, { text: "STMicroelectronics' family of 32-bit microcontrollers built on Arm Cortex-M cores." },
  ], { x: 0.5, y: 1.2, w: 3.8, h: 2.6, fontSize: 14 });
  const parts = [["STM32", "ST, 32-bit Arm MCU"], ["F4", "series with Cortex-M4 core"], ["07", "line within F4"], ["V", "100 pins"], ["G", "1 MB flash"], ["T6", "LQFP package, -40 to 85 °C"]];
  T(s, "Reading the part number STM32F407VGT6", { x: 4.7, y: 1.15, w: 4.8, h: 0.35, bold: true, fontSize: 15 });
  parts.forEach((p, i) => {
    const y = 1.6 + i * 0.55;
    box(s, 4.7, y, 1.0, 0.45, p[0], { fill: i % 2 ? K.paleSteel : K.paleAmber, b: true, fs: 14 });
    T(s, p[1], { x: 5.85, y, w: 3.6, h: 0.45, valign: "middle", fontSize: 14 });
  });
  src(s, "Source: ST STM32F405/407 datasheet DS8626; ST part-number scheme");
}
{
  const s = content("The STM32F407 Discovery board (STM32F407G-DISC1)",
    "The Discovery board is ST's low-cost development board for this chip. The on-board ST-LINK/V2-A means one USB cable powers the board, programs it, debugs it (breakpoints, watching variables) and gives a virtual serial port for logs. The four user LEDs are orange, green, red and blue (LD3 to LD6). The board also carries an accelerometer, a digital microphone and an audio DAC with a speaker driver, which this project does not use.");
  // board drawing
  const bx = 0.5, by = 1.15;
  s.addShape(pres.shapes.ROUNDED_RECTANGLE, { x: bx, y: by, w: 4.6, h: 3.9, rectRadius: 0.1, fill: { color: "DDE6DA" }, line: { color: K.green, width: 1.5 }, objectName: "board" });
  box(s, bx + 1.4, by + 0.15, 1.8, 0.75, "ST-LINK/V2-A\nUSB: power, flash, debug, logs", { fill: K.dark, c: K.white, fs: 11 });
  box(s, bx + 1.5, by + 1.35, 1.6, 1.3, "STM32F407VGT6\nCortex-M4F\n168 MHz", { fill: K.ink, c: K.white, fs: 12, b: true });
  ["F0A030", "2E7D5B", "C62828", "3A6F8F"].forEach((c, i) => {
    s.addShape(pres.shapes.OVAL, { x: bx + 1.6 + i * 0.4, y: by + 2.85, w: 0.22, h: 0.22, fill: { color: c }, line: { color: c }, objectName: "led " + i });
  });
  T(s, "4 user LEDs: warning stage", { x: bx + 1.1, y: by + 3.12, w: 2.4, h: 0.3, align: "center", fontSize: 11 });
  s.addShape(pres.shapes.OVAL, { x: bx + 0.35, y: by + 2.9, w: 0.45, h: 0.45, fill: { color: "1E4FA0" }, line: { color: K.ink }, objectName: "user button" });
  T(s, "user button: reverse", { x: bx + 0.1, y: by + 3.4, w: 1.4, h: 0.4, align: "center", fontSize: 11 });
  T(s, "pin headers: all 100 pins", { x: bx + 3.25, y: by + 1.4, w: 1.25, h: 0.8, fontSize: 11, align: "center" });
  stat(s, 5.5, 1.15, 1.9, "168", "MHz Cortex-M4 with FPU", K.ink);
  stat(s, 7.6, 1.15, 1.9, "1 MB", "flash for the program", K.steel);
  stat(s, 5.5, 2.75, 1.9, "192 KB", "RAM for data and logs", K.orange);
  stat(s, 7.6, 2.75, 1.9, "0", "extra programmers needed", K.green);
  T(s, "Also on the board but not used: accelerometer, microphone, audio DAC, USB OTG.", { x: 5.5, y: 4.35, w: 4.0, h: 0.6, fontSize: 12, color: K.mid });
  src(s, "Source: ST STM32F4DISCOVERY product page and user manual UM1472");
}
{
  const s = content("Why the F407 fits this project",
    "Map each project need to a feature of the chip. This is a stronger answer than saying it is the best microcontroller: it is the one whose features match this job. TIM1 and TIM3 capture the echo widths with a 1 MHz count, so one tick is 1 µs, which is 0.17 mm of distance (343 m/s × 1 µs / 2).");
  table(s, [
    ["What the project needs", "What the F407 provides"],
    ["Measure six echo widths to the microsecond", "Timers with input capture (TIM1, TIM3) at 1 MHz: 0.17 mm per tick"],
    ["Random firing delays", "Hardware random number generator (RNG)"],
    ["Speed-of-sound and tracking maths", "FPU: floating-point maths in hardware"],
    ["Settings sent at run time, checked for errors", "CRC unit"],
    ["Logs, filters and a small classifier", "192 KB RAM, 1 MB flash"],
    ["Program and debug with one cable", "On-board ST-LINK/V2-A"],
    ["Reverse switch and stage display", "User button and four LEDs on the board"],
    ["Room to join a car network later", "Two built-in CAN controllers"],
  ], { x: 0.5, y: 1.15, w: 9.0, colW: [4.0, 5.0], fontSize: 13 });
  src(s, "Source: ST DS8626; report Sec. 3.2");
}
{
  const s = content("Is it the best? Compare honestly",
    "Do not claim the F407 is best at everything; the guide may know the ESP32 has more RAM. The honest claim: the F407 is the best fit. The project needs precise timer capture, an RNG, floating point and a debugger, and needs no radio. The F407 is the Cortex-M4 part the course is built around, and its two CAN controllers keep a path open to a real vehicle network.");
  table(s, [
    ["", "Arduino Uno", "STM32F103 Blue Pill", "ESP32", "STM32F407 Discovery"],
    ["Core", "8-bit AVR, 16 MHz", "Cortex-M3, 72 MHz", "2 cores, 240 MHz", "Cortex-M4F, 168 MHz"],
    ["RAM", "2 KB", "20 KB", "520 KB", "192 KB"],
    ["Hardware floating point", "No", "No", "Yes", "Yes"],
    ["Hardware RNG", "No", "No", "Yes", "Yes"],
    ["On-board debugger", "No", "No (needs ST-LINK)", "Varies by board", "Yes, ST-LINK/V2-A"],
    ["CAN controller", "No", "1", "1 (TWAI)", "2"],
    ["Wi-Fi / Bluetooth", "No", "No", "Yes", "No (not needed)"],
  ], { x: 0.5, y: 1.15, w: 9.0, colW: [1.9, 1.6, 1.8, 1.7, 2.0], fontSize: 12, boldFirst: true });
  T(s, [{ text: "Verdict: ", options: { bold: true } }, { text: "best fit, not best at everything. It has every feature this job needs, a debugger on the board, and it is the Cortex-M4 the course teaches." }], { x: 0.5, y: 4.35, w: 9.0, h: 0.7, fontSize: 14 });
  src(s, "Sources: Microchip ATmega328P, ST STM32F103 and DS8626, Espressif ESP32 datasheets");
}
{
  const s = content("Input capture: how a timer measures an echo",
    "A timer is a hardware counter. Here it counts at 1 MHz. Input capture copies the counter value into a register the instant the pin changes, without waiting for the processor. The firmware reads the two copies in an interrupt and subtracts. Because the hardware took the timestamp, a late interrupt does not change the measurement.");
  const x0 = 0.8, y0 = 1.3;
  s.addShape(pres.shapes.LINE, { x: x0, y: y0 + 1.5, w: 8.4, h: 0, line: { color: K.line, width: 1 } });
  s.addShape(pres.shapes.LINE, { x: x0, y: y0 + 0.55, w: 6.5, h: 0.95, flipV: true, line: { color: K.steel, width: 2 } });
  T(s, "timer count rising at 1 MHz", { x: x0 + 6.6, y: y0 + 0.75, w: 2.6, h: 0.3, fontSize: 12, color: K.steel });
  s.addShape(pres.shapes.LINE, { x: x0, y: y0 + 2.3, w: 8.4, h: 0, line: { color: K.line, width: 1 } });
  s.addShape(pres.shapes.RECTANGLE, { x: x0 + 1.3, y: y0 + 1.95, w: 4.0, h: 0.35, fill: { color: K.green }, line: { color: K.green }, objectName: "echo high" });
  T(s, "Echo line", { x: x0 - 0.3, y: y0 + 2.4, w: 1.2, h: 0.3, fontSize: 12 });
  [[1.3, "rising edge: count = 1,200"], [5.3, "falling edge: count = 7,030"]].forEach(([dx, t]) => {
    s.addShape(pres.shapes.LINE, { x: x0 + dx, y: y0 + 0.5, w: 0, h: 1.8, line: { color: K.amber, width: 1.5, dashType: "dash" } });
    T(s, t, { x: x0 + dx - 1.0, y: y0 + 0.15, w: 2.2, h: 0.3, fontSize: 12, align: "center", bold: true });
  });
  steps(s, [
    "Width = 7,030 - 1,200 = 5,830 ticks = 5,830 µs",
    "d = 343 × 0.00583 / 2 = 1.00 m",
    "One tick is 1 µs, or 0.17 mm of distance",
  ], 0.5, 3.95, 9.0, 0.37, 14);
}
{
  const s = content("Peripherals used, and what each one does",
    "Each peripheral is a hardware block on the chip that does one job without the processor. The resistor divider: with 1 kΩ in series and 2 kΩ to ground, 5 V becomes 5 × 2/3 = 3.3 V, safe for the STM32 input. These resistor values are an example; the report only specifies a 5 V to 3.3 V divider.");
  const P = [
    ["GPIO outputs", "7 trigger lines, one per HC-SR04"],
    ["Timer capture", "TIM1 and TIM3 time the echo widths"],
    ["Timer PWM", "makes the buzzer tone through a transistor"],
    ["RNG", "picks each 0 to 15 ms firing delay"],
    ["1-Wire on a GPIO", "reads the DS18B20 temperature"],
    ["User button and LEDs", "reverse gear input and stage display"],
    ["USB through ST-LINK", "logs out, new thresholds in"],
    ["CRC unit", "rejects corrupted setting commands"],
  ];
  P.forEach((p, i) => {
    const col = i % 2, row = Math.floor(i / 2);
    const x = 0.5 + col * 4.6, y = 1.15 + row * 0.82;
    badge(s, i + 1, x, y + 0.08, 0.34);
    T(s, [{ text: p[0], options: { bold: true, breakLine: true } }, { text: p[1] }], { x: x + 0.48, y, w: 3.9, h: 0.75, fontSize: 14 });
  });
  s.addShape(pres.shapes.ROUNDED_RECTANGLE, { x: 0.5, y: 4.48, w: 9.0, h: 0.6, rectRadius: 0.08, fill: { color: K.paleAmber }, line: { color: K.paleAmber }, objectName: "divider note" });
  T(s, "Echo is 5 V but the STM32 is a 3.3 V chip: a resistor divider (e.g. 1 kΩ + 2 kΩ) brings 5 V down to 3.3 V on each echo line.", { x: 0.65, y: 4.55, w: 8.7, h: 0.5, fontSize: 13, valign: "middle" });
}

// =============== PART 4
sec("Part 4: CAN");
divider("Part 4", "CAN, and why it was dropped", "CAN is the network that joins the computers inside a car. An earlier version of the project used it; the final version does not.");
{
  const s = content("What CAN is",
    "CAN (Controller Area Network) was presented by Bosch at the SAE congress in Detroit in February 1986 and standardised as ISO 11898 in 1993. Every node sees every message. Each message has an identifier that says what it is (for example 'wheel speed'), not who it is for. If two nodes start at the same moment, the one with the lower identifier wins without either message being damaged; this is called arbitration. The two wires carry opposite signals; noise hits both equally, so the difference survives. A 120 Ω resistor at each end of the bus stops reflections. Classic CAN runs up to 1 Mbit/s with up to 8 data bytes; CAN FD (2012) carries up to 64 bytes.");
  // bus diagram
  const y1 = 3.75, y2 = 4.0;
  s.addShape(pres.shapes.LINE, { x: 0.7, y: y1, w: 8.6, h: 0, line: { color: K.amber, width: 3 } });
  s.addShape(pres.shapes.LINE, { x: 0.7, y: y2, w: 8.6, h: 0, line: { color: K.steel, width: 3 } });
  T(s, "CAN_H", { x: 0.0, y: y1 - 0.15, w: 0.65, h: 0.3, fontSize: 10, align: "right" });
  T(s, "CAN_L", { x: 0.0, y: y2 - 0.12, w: 0.65, h: 0.3, fontSize: 10, align: "right" });
  [0.7, 9.1].forEach((x, i) => box(s, x, y2 + 0.2, 0.55, 0.35, "120 Ω", { fill: K.grey, fs: 10 }));
  ["Engine ECU", "ABS ECU", "Gearbox ECU", "Park assist", "Cluster"].forEach((n, i) => {
    const x = 1.2 + i * 1.6;
    box(s, x, y1 - 1.05, 1.3, 0.6, n, { fill: i === 3 ? K.amber : K.dark, c: i === 3 ? K.ink : K.white, fs: 12, b: true });
    s.addShape(pres.shapes.LINE, { x: x + 0.65, y: y1 - 0.45, w: 0, h: 0.7, line: { color: K.mid, width: 1 } });
  });
  steps(s, [
    ["Controller Area Network", "Bosch, 1986; ISO 11898 (1993)"],
    ["Two twisted wires", "differential, so noise cancels"],
    ["Messages carry an ID", "every node hears every message; lower ID wins"],
  ], 0.5, 1.1, 9.0, 0.48, 14);
  src(s, "Source: CAN in Automation (CiA), History of CAN technology");
}
{
  const s = content("Where CAN would fit in a real parking system",
    "In a production car the park-assist ECU does not have its own gear switch or wheel sensor. It listens on CAN for the gearbox ECU's 'reverse engaged' message and the ABS ECU's wheel-speed message, and may send zone distances to the instrument cluster for a display. That is why the earlier version of the report added a second board to play the rest of the car.");
  box(s, 0.5, 1.4, 1.7, 0.8, "Gearbox ECU", { fill: K.dark, c: K.white, b: true });
  box(s, 0.5, 2.7, 1.7, 0.8, "ABS ECU", { fill: K.dark, c: K.white, b: true });
  box(s, 0.5, 4.0, 1.7, 0.8, "Body ECU", { fill: K.dark, c: K.white, b: true });
  box(s, 4.3, 2.5, 2.0, 1.2, "Park-assist ECU", { fill: K.amber, b: true, fs: 15 });
  box(s, 7.8, 2.7, 1.7, 0.8, "Instrument cluster", { fill: K.dark, c: K.white, b: true });
  arrow(s, 2.25, 1.8, 4.25, 2.7, K.mid); T(s, "reverse engaged", { x: 2.9, y: 1.6, w: 1.6, h: 0.3, fontSize: 12, color: K.dark });
  arrow(s, 2.25, 3.1, 4.25, 3.1, K.mid); T(s, "wheel speed", { x: 2.6, y: 2.8, w: 1.4, h: 0.3, fontSize: 12, color: K.dark });
  arrow(s, 2.25, 4.4, 4.25, 3.5, K.mid); T(s, "outside temperature", { x: 2.9, y: 4.25, w: 1.8, h: 0.3, fontSize: 12, color: K.dark });
  arrow(s, 6.35, 3.1, 7.75, 3.1, K.mid); T(s, "zone distances", { x: 6.4, y: 2.8, w: 1.4, h: 0.3, fontSize: 12, color: K.dark });
  T(s, "All of these travel as CAN messages on one shared bus.", { x: 4.3, y: 1.4, w: 5.2, h: 0.6, fontSize: 14 });
}
{
  const s = content("Why this project no longer uses CAN",
    "Say it this way to the guide: CAN only ever carried signals that the bench had to fake. Removing it removed a second board, two transceivers and the bus wiring without weakening the research claim, which is about the sensors and the firing scheme. The F407 still has two CAN controllers, so a vehicle version would add one transceiver chip and listen to the real gear and speed messages.");
  steps(s, [
    ["Needs two nodes", "CAN needs a second board just to send fake gear and speed messages"],
    ["Extra parts, no new result", "a second board, two transceivers and termination, but no new sensing result"],
    ["Claim does not depend on it", "the research is about the sensors and the firing scheme, which work without CAN"],
    ["Cheaper and simpler", "parts beyond the Discovery board now cost under ₹1,000"],
    ["Door left open", "the F407's two CAN controllers can join a real car later with one transceiver chip"],
  ], 0.5, 1.2, 9.0, 0.75, 14);
}
{
  const s = content("What replaced each CAN signal",
    "Without wheel speed from CAN, the firmware estimates how fast the car is closing on an obstacle from its own successive readings (the alpha-beta tracker), and uses a physical limit for the plausibility check: below 2 m/s the distance cannot change by more than 33 cm in one 165 ms scan cycle.");
  table(s, [
    ["Signal in a car (over CAN)", "What this project uses instead"],
    ["Reverse gear engaged", "User button on the Discovery board"],
    ["Wheel speed", "Closing speed from the tracker; 2 m/s plausibility limit"],
    ["Outside air temperature", "DS18B20 read directly over 1-Wire"],
    ["Zone distances to the cluster", "Buzzer stages and the four on-board LEDs"],
    ["Calibration from a tester", "Commands over USB, checked by CRC, applied at cycle start"],
  ], { x: 0.5, y: 1.2, w: 9.0, colW: [3.6, 5.4], fontSize: 14 });
  src(s, "Source: report Sec. 2, 5.1, 5.2 and Table 2 (R7, R9)");
}

// =============== PART 5
sec("Part 5: How the system works");
divider("Part 5", "How the system works", "The hardware, where the sensors go, the warning stages, the scan cycle, the two state machines and the algorithm.");
{
  const s = content("The final hardware",
    "This is everything on the bench. Seven HC-SR04 modules: six for the zones and one test source that imitates another car's sensor. The board is powered and logged through its USB cable. Seven modules draw about 105 mA (7 × 15 mA).");
  box(s, 3.6, 1.6, 2.8, 2.4, "STM32F407\nDiscovery\n(park-assist ECU)", { fill: K.amber, b: true, fs: 15 });
  box(s, 0.4, 1.3, 2.3, 0.8, "6 HC-SR04\nzone sensors", { fill: K.dark, c: K.white, b: true });
  box(s, 0.4, 2.45, 2.3, 0.6, "resistor dividers", { fill: K.grey });
  box(s, 0.4, 3.4, 2.3, 0.8, "7th HC-SR04\ntest source", { fill: K.steel, c: K.white, b: true });
  arrow(s, 2.75, 1.5, 3.55, 1.9, K.mid); T(s, "Trig", { x: 2.8, y: 1.3, w: 0.7, h: 0.25, fontSize: 11 });
  arrow(s, 1.55, 2.15, 1.55, 2.4, K.mid);
  arrow(s, 2.75, 2.75, 3.55, 2.75, K.mid); T(s, "Echo", { x: 2.8, y: 2.45, w: 0.7, h: 0.25, fontSize: 11 });
  arrow(s, 3.55, 3.6, 2.75, 3.8, K.mid);
  box(s, 7.3, 1.2, 2.3, 0.6, "DS18B20 (1-Wire)", { fill: K.grey });
  box(s, 7.3, 2.0, 2.3, 0.6, "Buzzer + transistor", { fill: K.grey });
  box(s, 7.3, 2.8, 2.3, 0.6, "Laptop over USB", { fill: K.grey });
  arrow(s, 7.25, 1.5, 6.45, 2.0, K.mid);
  arrow(s, 6.45, 2.3, 7.25, 2.3, K.mid);
  arrow(s, 6.45, 2.9, 7.25, 3.1, K.mid);
  T(s, "On the board itself: user button (reverse), four LEDs (stage), ST-LINK (power, flash, logs).", { x: 3.6, y: 4.15, w: 6.0, h: 0.5, fontSize: 13, color: K.dark });
  T(s, "Bill: 1 Discovery board, 7 HC-SR04, 1 DS18B20, buzzer with transistor, resistors, wiring, bumper board.", { x: 0.5, y: 4.7, w: 9.0, h: 0.4, fontSize: 13 });
  src(s, "Source: report Sec. 5.1 and Table 3");
}
{
  const s = content("Where the sensors sit",
    "Names: RL = rear left, RCL = rear centre left, RCR = rear centre right, RR = rear right, FL and FR = front left and right corners. Four rear sensors match what most entry-level cars use to pass AIS-145. The 0.50 m height and 0.40 to 0.45 m spacing come from the report.");
  // rear bumper
  s.addShape(pres.shapes.RECTANGLE, { x: 0.8, y: 1.6, w: 5.0, h: 0.3, fill: { color: K.dark }, line: { color: K.dark }, objectName: "rear bumper" });
  T(s, "rear bumper (top view), sensors 0.50 m above the floor", { x: 0.8, y: 1.2, w: 5.0, h: 0.3, fontSize: 12, color: K.mid });
  ["RL", "RCL", "RCR", "RR"].forEach((n, i) => {
    const x = 1.15 + i * 1.3;
    box(s, x, 1.95, 0.7, 0.4, n, { fill: K.amber, b: true, fs: 12 });
    s.addShape(pres.shapes.ARC, { x: x - 0.25, y: 1.6, w: 1.2, h: 1.6, angleRange: [45, 135], line: { color: K.amber, width: 1.5, transparency: 30 }, objectName: "beam " + n });
  });
  T(s, "0.40 to 0.45 m apart", { x: 1.6, y: 3.3, w: 3.4, h: 0.3, fontSize: 12, align: "center" });
  // front corners
  s.addShape(pres.shapes.RECTANGLE, { x: 0.8, y: 4.35, w: 5.0, h: 0.3, fill: { color: K.dark }, line: { color: K.dark }, objectName: "front bumper" });
  box(s, 0.8, 3.9, 0.7, 0.4, "FL", { fill: K.steel, c: K.white, b: true, fs: 12 });
  box(s, 5.1, 3.9, 0.7, 0.4, "FR", { fill: K.steel, c: K.white, b: true, fs: 12 });
  T(s, "front bumper: corner sensors only", { x: 1.6, y: 4.7, w: 3.4, h: 0.3, fontSize: 12, color: K.mid, align: "center" });
  steps(s, [
    ["Four rear", "cover the full width where most parking contact happens"],
    ["Two front corners", "catch walls and pillars when turning in"],
    ["Seventh module", "the test source, pointed at the bumper during interference tests"],
  ], 6.3, 1.3, 3.2, 1.1, 14);
}
{
  const s = content("Four warning stages",
    "FAR starts at 1.60 m at the rear and 1.20 m at the front, as on production cars. NEAR (1.0 m) and CLOSE (0.6 m) match the two AIS-145 test zones. STOP at 0.30 m gives a continuous tone. The report does not fix exact beep rates; production cars use faster beeps for closer stages. One on-board LED marks each stage.");
  const zones = [["STOP", "≤ 0.30 m", "continuous tone", K.red], ["CLOSE", "≤ 0.60 m", "fast beeps", K.orange], ["NEAR", "≤ 1.00 m", "faster beeps", K.amber], ["FAR", "≤ 1.60 m rear, 1.20 m front", "slow beeps", K.green]];
  s.addShape(pres.shapes.RECTANGLE, { x: 0.5, y: 1.2, w: 0.3, h: 3.8, fill: { color: K.dark }, line: { color: K.dark }, objectName: "bumper side" });
  const widths = [1.0, 1.7, 2.6, 3.8];
  zones.slice().reverse().forEach((z, ri) => {
    const i = 3 - ri;
    s.addShape(pres.shapes.RECTANGLE, { x: 0.8, y: 1.2, w: widths[i], h: 3.8, fill: { color: z[3], transparency: 15 }, line: { color: K.white, width: 1 }, objectName: "zone " + z[0] });
  });
  zones.forEach((z, i) => {
    const x = 0.8 + (i ? widths[i - 1] : 0);
    T(s, z[0], { x: x + 0.05, y: 1.3, w: widths[i] - (i ? widths[i - 1] : 0) - 0.1, h: 0.3, fontSize: 12, bold: true, color: K.white, align: "center" });
  });
    table(s, [
    ["Stage", "Starts at", "Sound"],
  ].concat(zones.slice().reverse().map(z => [z[0], z[1], z[2]])), { x: 4.9, y: 1.2, w: 4.6, colW: [1.0, 2.1, 1.5], fontSize: 13, boldFirst: true });
  T(s, "NEAR and CLOSE line up with the 1.0 m and 0.6 m AIS-145 test zones.", { x: 4.9, y: 3.8, w: 4.6, h: 0.6, fontSize: 13, color: K.dark });
  src(s, "Sources: AIS-145; Škoda Yeti manual (parking aid); Volvo Park Assist pages; report Sec. 5.3");
}
{
  const s = content("Hysteresis stops the chime from flickering",
    "Hysteresis means the threshold to enter a stage is different from the threshold to leave it. Readings wobble by a centimetre or two. With one threshold at 0.60 m, a reading going 0.59, 0.61, 0.59 would switch the stage every scan cycle and the chime would stutter. With a 5 cm gap, the zone enters CLOSE at 0.60 m and leaves only above 0.65 m.");
  const d = [0.72, 0.68, 0.64, 0.61, 0.59, 0.61, 0.59, 0.62, 0.60, 0.63, 0.66, 0.67];
  s.addChart(pres.charts.LINE, [
    { name: "Reading (m)", labels: d.map((_, i) => String(i + 1)), values: d },
    { name: "Enter CLOSE 0.60 m", labels: d.map((_, i) => String(i + 1)), values: d.map(() => 0.60) },
    { name: "Leave CLOSE 0.65 m", labels: d.map((_, i) => String(i + 1)), values: d.map(() => 0.65) },
  ], {
    x: 0.4, y: 1.1, w: 5.6, h: 3.9, showTitle: true, title: "Distance readings by scan cycle", titleFontSize: 12, titleFontFace: "+mn-lt", titleColor: "1B242B",
    chartColors: ["3A6F8F", "C62828", "2E7D5B"], lineSize: 2, lineDataSymbol: "none", showLegend: true, legendPos: "b", legendFontSize: 11, legendFontFace: "+mn-lt",
    catAxisLabelColor: "26343D", valAxisLabelColor: "26343D", catAxisLabelFontFace: "+mn-lt", valAxisLabelFontFace: "+mn-lt", catAxisLabelFontSize: 11, valAxisLabelFontSize: 11,
    valAxisMinVal: 0.5, valAxisMaxVal: 0.75, valAxisLabelFormatCode: "0.00", valGridLine: { color: "E3E7EA", size: 0.5 }, catGridLine: { style: "none" },
  });
  steps(s, [
    ["One threshold", "0.59, 0.61, 0.59 flips the stage each cycle"],
    ["Two thresholds", "enter CLOSE at 0.60 m, leave above 0.65 m"],
    ["Result", "the zone stays in CLOSE from cycle 5 to 10 and the chime is steady"],
  ], 6.3, 1.3, 3.2, 1.15, 14);
}
{
  const s = content("The scan cycle: pair firing with random delays",
    "A slot is 55 ms: a random wait of 0 to 15 ms from the RNG, then a 40 ms listening window (an echo from 2.5 m returns in 14.6 ms, but an HC-SR04 that hears nothing holds Echo high for about 38 ms). Two sensors far apart fire in the same slot. Three slots make one 165 ms scan cycle, so each zone updates 1/0.165 = 6.1 times a second. When an obstacle is under 0.6 m, a focus mode gives that zone 9 updates a second (R3).");
  const x0 = 0.6, W = 8.8, sc = W / 165;
  const slots = [["RL + RCR", K.amber], ["RCL + RR", K.steel], ["FL + FR", K.green]];
  slots.forEach((sl, i) => {
    const x = x0 + i * 55 * sc;
    s.addShape(pres.shapes.RECTANGLE, { x, y: 1.6, w: 15 * sc, h: 0.7, fill: { color: K.grey }, line: { color: K.white, width: 1 }, objectName: "random wait " + i });
    s.addShape(pres.shapes.RECTANGLE, { x: x + 15 * sc, y: 1.6, w: 40 * sc, h: 0.7, fill: { color: sl[1] }, line: { color: K.white, width: 1 }, objectName: "listen " + i });
    T(s, "0-15 ms\nwait", { x, y: 1.6, w: 15 * sc, h: 0.7, align: "center", valign: "middle", fontSize: 10, color: K.dark });
    T(s, sl[0] + "\n40 ms listen", { x: x + 15 * sc, y: 1.6, w: 40 * sc, h: 0.7, align: "center", valign: "middle", fontSize: 12, bold: true, color: i === 0 ? K.ink : K.white });
    T(s, "slot " + (i + 1) + ": 55 ms", { x, y: 2.35, w: 55 * sc, h: 0.3, align: "center", fontSize: 12, color: K.mid });
  });
  T(s, "one scan cycle = 3 × 55 ms = 165 ms", { x: x0, y: 1.2, w: W, h: 0.3, align: "center", fontSize: 13, bold: true });
  stat(s, 0.5, 2.95, 2.8, "165 ms", "one full scan of all six zones");
  stat(s, 3.6, 2.95, 2.8, "6.1 / s", "updates per zone (target 6)", K.steel);
  stat(s, 6.7, 2.95, 2.8, "9 / s", "for the closest zone under 0.6 m", K.orange);
  T(s, "Pairs are chosen far apart so each sensor hears its own echo first.", { x: 0.5, y: 4.65, w: 9.0, h: 0.4, fontSize: 14 });
}
{
  const s = content("State machines in plain words",
    "A finite state machine (FSM) is a way of designing behaviour as a small set of states. The system is always in exactly one state. Events (a button press, a sensor fault, a distance crossing a threshold) cause transitions. Each state decides the outputs. FSMs are easy to draw, easy to test one transition at a time, and easy to explain to a guide, which is why production ECUs are specified this way.");
  steps(s, [
    ["State", "where the system is now; it is always in exactly one"],
    ["Event", "something that happens: button pressed, sensor lost"],
    ["Transition", "the arrow from one state to the next when an event occurs"],
    ["Output", "what the state does: tone on, LED on, sensors firing"],
  ], 0.5, 1.2, 4.6, 0.8, 14);
  T(s, "Everyday example: a coin turnstile", { x: 5.5, y: 1.2, w: 4, h: 0.3, bold: true, fontSize: 14 });
  box(s, 5.6, 2.2, 1.5, 0.8, "LOCKED", { fill: K.dark, c: K.white, b: true, shape: pres.shapes.OVAL });
  box(s, 8.0, 2.2, 1.5, 0.8, "UNLOCKED", { fill: K.amber, b: true, shape: pres.shapes.OVAL });
  arrow(s, 7.1, 2.4, 8.0, 2.4, K.ink); T(s, "coin", { x: 7.15, y: 2.05, w: 0.8, h: 0.3, fontSize: 12, align: "center" });
  arrow(s, 8.0, 2.85, 7.1, 2.85, K.ink); T(s, "push", { x: 7.15, y: 2.9, w: 0.8, h: 0.3, fontSize: 12, align: "center" });
  T(s, "Two states, two events. The parking system uses the same idea twice: one machine for the whole system, one for each zone.", { x: 5.5, y: 3.5, w: 4.0, h: 1.2, fontSize: 13, color: K.dark });
}
{
  const s = content("The system state machine",
    "SELF-TEST runs at power-up and checks that every sensor answers. STANDBY waits with sensors idle. ACTIVE runs the scan cycle while reverse is selected (the user button). DEGRADED means one sensor is lost: the others keep working and a 3 s fault tone sounds, as on production cars. FAILED means the system cannot give a safe warning (self-test fails or more sensors are lost) and it signals the fault instead of pretending to work.");
  const st = {
    SELF: [0.5, 2.3, "SELF-TEST"], STBY: [2.75, 2.3, "STANDBY"], ACT: [5.0, 2.3, "ACTIVE"], DEG: [7.4, 2.3, "DEGRADED"], FAIL: [5.0, 4.2, "FAILED"],
  };
  Object.entries(st).forEach(([k, v]) => box(s, v[0], v[1], 1.75, 0.75, v[2], { fill: k === "ACT" ? K.green : k === "DEG" ? K.orange : k === "FAIL" ? K.red : K.dark, c: K.white, b: true, shape: pres.shapes.OVAL, fs: 13 }));
  arrow(s, 2.25, 2.67, 2.75, 2.67, K.ink); T(s, "all OK", { x: 1.95, y: 1.95, w: 1.1, h: 0.3, fontSize: 11, align: "center" });
  arrow(s, 4.5, 2.5, 5.0, 2.5, K.ink); T(s, "reverse on", { x: 4.05, y: 1.65, w: 1.4, h: 0.3, fontSize: 11, align: "center" });
  arrow(s, 5.0, 2.9, 4.5, 2.9, K.ink); T(s, "reverse off", { x: 4.05, y: 3.1, w: 1.4, h: 0.3, fontSize: 11, align: "center" });
  arrow(s, 6.75, 2.5, 7.4, 2.5, K.ink); T(s, "1 sensor lost", { x: 6.4, y: 1.65, w: 1.6, h: 0.3, fontSize: 11, align: "center" });
  arrow(s, 7.4, 2.9, 6.75, 2.9, K.ink); T(s, "sensor back", { x: 6.4, y: 3.1, w: 1.4, h: 0.3, fontSize: 11, align: "center" });
  arrow(s, 8.1, 3.1, 6.6, 4.3, K.red); T(s, "more lost", { x: 7.6, y: 3.75, w: 1.2, h: 0.3, fontSize: 11, color: K.red });
  arrow(s, 1.4, 3.1, 5.0, 4.5, K.red); T(s, "self-test fails", { x: 2.2, y: 3.95, w: 1.6, h: 0.3, fontSize: 11, color: K.red });
  T(s, "Entering DEGRADED or FAILED sounds a 3 s fault tone.", { x: 0.5, y: 1.15, w: 9.0, h: 0.35, fontSize: 14 });
  src(s, "Source: report Sec. 5.3, Fig. 3a; Škoda Yeti manual (fault tone)");
}
{
  const s = content("The zone state machine (one per sensor)",
    "Each of the six zones runs its own copy. Going closer, a zone moves right when the distance drops below the threshold. Going away, it moves back left only when the distance rises 5 cm above that threshold. The loudest zone sets the buzzer: if any zone is in STOP, the tone is continuous.");
  const Z = [["CLEAR", K.grey, K.ink], ["FAR", K.green, K.white], ["NEAR", K.amber, K.ink], ["CLOSE", K.orange, K.white], ["STOP", K.red, K.white]];
  const enter = ["< 1.60 m", "< 1.00 m", "< 0.60 m", "< 0.30 m"], leave = ["> 1.65 m", "> 1.05 m", "> 0.65 m", "> 0.35 m"];
  Z.forEach((z, i) => box(s, 0.5 + i * 1.95, 2.3, 1.2, 0.75, z[0], { fill: z[1], c: z[2], b: true, shape: pres.shapes.OVAL, fs: 13 }));
  for (let i = 0; i < 4; i++) {
    const x1 = 0.5 + i * 1.95 + 1.2, x2 = 0.5 + (i + 1) * 1.95;
    arrow(s, x1, 2.5, x2, 2.5, K.ink); T(s, enter[i], { x: x1 - 0.1, y: 1.95, w: 0.95, h: 0.3, fontSize: 11, align: "center" });
    arrow(s, x2, 2.85, x1, 2.85, K.mid); T(s, leave[i], { x: x1 - 0.1, y: 3.1, w: 0.95, h: 0.3, fontSize: 11, align: "center", color: K.mid });
  }
  T(s, "Front zones use 1.20 m instead of 1.60 m for FAR.", { x: 0.5, y: 3.75, w: 9.0, h: 0.35, fontSize: 14 });
  T(s, "The closest zone decides the sound; any zone in STOP gives a continuous tone.", { x: 0.5, y: 4.15, w: 9.0, h: 0.35, fontSize: 14 });
}
{
  const s = content("The algorithm, one reading at a time",
    "This is the processing chain for every reading. Steps 1 to 3 measure. Steps 4 to 6 decide whether the reading is a real obstacle. Steps 7 and 8 keep track of it over time. Step 9 turns it into a warning. The next slides explain steps 4 to 8.");
  const S = [
    "1. Random wait\n0-15 ms (RNG), trigger", "2. Capture echo\nwidth (timer)", "3. Distance\nd = c(T)·t / 2",
    "6. Confirm over\n3 readings", "5. Plausibility\n≤ 33 cm per cycle", "4. Firing-delay\ncheck",
    "7. Track: speed,\ntime to contact", "8. Obstacle memory\nif it vanishes", "9. Zone FSM →\nbuzzer, LEDs, log",
  ];
  S.forEach((t, i) => {
    const row = Math.floor(i / 3), col = row === 1 ? 2 - (i % 3) : i % 3;
    const x = 0.6 + col * 3.15, y = 1.2 + row * 1.3;
    box(s, x, y, 2.5, 0.85, t, { fill: row === 1 ? K.paleAmber : row === 2 ? K.paleSteel : K.grey, fs: 13, b: false });
  });
  // arrows
  arrow(s, 3.1, 1.62, 3.75, 1.62, K.ink); arrow(s, 6.25, 1.62, 6.9, 1.62, K.ink);
  arrow(s, 8.15, 2.05, 8.15, 2.5, K.ink);
  arrow(s, 6.9, 2.92, 6.25, 2.92, K.ink); arrow(s, 3.75, 2.92, 3.1, 2.92, K.ink);
  arrow(s, 1.85, 3.35, 1.85, 3.8, K.ink);
  arrow(s, 3.1, 4.22, 3.75, 4.22, K.ink); arrow(s, 6.25, 4.22, 6.9, 4.22, K.ink);
  T(s, "measure", { x: 0.6, y: 0.95, w: 2, h: 0.25, fontSize: 11, color: K.mid });
}
{
  const s = content("The firing-delay check: the core trick",
    "A real echo depends only on the distance to the object, so it reads the same whatever delay we chose. A pulse from another car arrives at a moment that has nothing to do with our firing time. Each extra millisecond of our delay shifts where that pulse appears by 343 × 0.001 / 2 = 17 cm. The chance a foreign pulse lands inside a ±3 cm window by luck is about 0.35 ms out of 15 ms, 2.3 %. Passing two more readings as well: about 0.05 %.");
  T(s, "If a reading moves when we change our firing time, it is not a real object.", { x: 0.5, y: 1.15, w: 9.0, h: 0.5, fontFace: "Cambria", fontSize: 18, bold: true, color: K.steel });
  table(s, [
    ["", "Our delay 3 ms", "Our delay 5 ms", "Verdict"],
    ["Real wall", "0.80 m", "0.80 m", "same: keep"],
    ["Other car's pulse", "1.20 m", "1.20 - 2 × 0.17 = 0.86 m", "moved: reject"],
  ], { x: 0.5, y: 1.85, w: 9.0, colW: [2.0, 1.8, 3.4, 1.8], fontSize: 13, boldFirst: true });
  stat(s, 0.5, 3.35, 2.8, "17 cm", "shift per ms of firing delay for a foreign pulse", K.ink);
  stat(s, 3.6, 3.35, 2.8, "2.3 %", "chance it lands inside ±3 cm by luck", K.orange);
  stat(s, 6.7, 3.35, 2.8, "0.05 %", "chance it is also confirmed twice more (R4 target 1 %)", K.green);
}
{
  const s = content("Plausibility check and confirmation",
    "Parking speed is below 2 m/s (7.2 km/h). Between two readings of the same zone, 165 ms apart, the distance cannot change by more than 2 × 0.165 = 0.33 m. A larger jump is held as suspect, not thrown away: if the next readings agree with it, it becomes real (for example a person stepping behind the car). A new obstacle needs three agreeing readings before it is confirmed. Be ready for one question here: three readings 165 ms apart take up to about 0.5 s, while R5 asks for a first warning within 300 ms, so the bench test will show whether the first warning comes from the first reading or after confirmation.");
  const r = [1.20, 1.15, 1.10, 0.42, 1.01, 0.96, 0.91];
  const x0 = 0.8, y0 = 1.3, H = 2.6, sc = H / 1.4;
  s.addShape(pres.shapes.LINE, { x: x0, y: y0 + H, w: 8.2, h: 0, line: { color: K.line, width: 1 } });
  r.forEach((v, i) => {
    const x = x0 + 0.4 + i * 1.15, y = y0 + H - v * sc;
    const bad = i === 3;
    s.addShape(pres.shapes.OVAL, { x: x - 0.11, y: y - 0.11, w: 0.22, h: 0.22, fill: { color: bad ? K.red : K.steel }, line: { color: bad ? K.red : K.steel }, objectName: "reading " + i });
    T(s, v.toFixed(2) + " m", { x: x - 0.45, y: y - 0.42, w: 0.9, h: 0.25, align: "center", fontSize: 11, color: bad ? K.red : K.ink, bold: bad });
    T(s, "cycle " + (i + 1), { x: x - 0.45, y: y0 + H + 0.05, w: 0.9, h: 0.25, align: "center", fontSize: 10, color: K.mid });
  });
  T(s, "jump of 0.68 m in 165 ms: impossible below 2 m/s, held as suspect", { x: 4.0, y: y0 + H - 0.42 * sc + 0.15, w: 4.8, h: 0.3, fontSize: 12, color: K.red });
  steps(s, [
    ["Limit", "below 2 m/s, a zone can change by at most 33 cm per 165 ms cycle"],
    ["Confirm", "a new obstacle must appear in 3 readings in a row before it warns"],
  ], 0.5, 4.3, 9.0, 0.38, 14);
}
{
  const s = content("Tracking: closing speed and time to contact",
    "An alpha-beta filter is a simple tracker with two numbers per zone: distance and closing speed. Every cycle it predicts the new distance from the old one and the speed, compares with the measurement, and corrects both by fixed fractions alpha and beta (between 0 and 1). Small alpha and beta smooth more but react more slowly. Time to contact (TTC) = distance / closing speed. This is how the system knows the car is moving without a wheel-speed signal.");
  steps(s, [
    ["Predict", "expected distance = last distance - speed × 0.165 s"],
    ["Compare", "error = measured distance - expected distance"],
    ["Correct", "distance = expected + α × error;  speed = speed + (β / 0.165 s) × error"],
    ["Use", "time to contact = distance / closing speed"],
  ], 0.5, 1.2, 5.4, 0.85, 14);
  s.addShape(pres.shapes.ROUNDED_RECTANGLE, { x: 6.2, y: 1.2, w: 3.3, h: 3.4, rectRadius: 0.08, fill: { color: K.paleSteel }, line: { color: K.paleSteel }, objectName: "ttc example" });
  T(s, "Example", { x: 6.4, y: 1.35, w: 2.9, h: 0.3, bold: true, fontSize: 15 });
  T(s, "0.90 m", { x: 6.4, y: 1.8, w: 2.9, h: 0.55, fontFace: "Cambria", fontSize: 28, bold: true });
  T(s, "closing at 0.30 m/s", { x: 6.4, y: 2.35, w: 2.9, h: 0.3, fontSize: 14 });
  T(s, "TTC = 3.0 s", { x: 6.4, y: 2.9, w: 2.9, h: 0.55, fontFace: "Cambria", fontSize: 28, bold: true, color: K.orange });
  T(s, "R6 checks the tracked distance on a kerb to within 5 cm.", { x: 6.4, y: 3.6, w: 2.9, h: 0.8, fontSize: 13 });
}
{
  const s = content("Obstacle memory: the kerb that disappears",
    "Side view: the sensor is 0.50 m above the floor. A 0.15 m kerb is inside the beam when far away, but as the car backs up it drops below the beam at about 1.3 m (figure from the report). A naive system would go silent just as the kerb gets dangerous. Here, a confirmed obstacle that vanishes while the car was closing on it is kept, and its distance is reduced at the last measured closing speed until the car stops. The target R6: track it to the 0.30 m stop point within 5 cm.");
  s.addShape(pres.shapes.LINE, { x: 0.5, y: 4.0, w: 9.0, h: 0, line: { color: K.dark, width: 2 } });
  T(s, "floor", { x: 0.5, y: 4.05, w: 0.8, h: 0.25, fontSize: 11, color: K.mid });
  box(s, 0.5, 2.55, 0.5, 0.35, "S", { fill: K.amber, b: true });
  s.addShape(pres.shapes.LINE, { x: 0.5, y: 2.9, w: 0.0, h: 1.1, line: { color: K.mid, width: 1, dashType: "dash" } });
  T(s, "0.50 m", { x: 0.55, y: 3.3, w: 0.7, h: 0.25, fontSize: 11 });
  s.addShape(pres.shapes.LINE, { x: 1.0, y: 2.72, w: 8.0, h: 1.0, line: { color: K.amber, width: 1.5 } });
  s.addShape(pres.shapes.LINE, { x: 1.0, y: 1.7, w: 8.0, h: 1.02, flipV: true, line: { color: K.amber, width: 1.5 } });
  T(s, "beam", { x: 7.8, y: 2.35, w: 0.8, h: 0.3, fontSize: 12, color: K.amber });
  s.addShape(pres.shapes.RECTANGLE, { x: 3.6, y: 3.6, w: 0.35, h: 0.4, fill: { color: K.red }, line: { color: K.red }, objectName: "kerb near" });
  T(s, "kerb 0.15 m at 1.3 m: below the beam", { x: 2.3, y: 4.1, w: 3.0, h: 0.3, fontSize: 12, color: K.red });
  s.addShape(pres.shapes.RECTANGLE, { x: 7.6, y: 3.6, w: 0.35, h: 0.4, fill: { color: K.green }, line: { color: K.green }, objectName: "kerb far" });
  T(s, "far away: inside the beam", { x: 6.6, y: 4.1, w: 2.4, h: 0.3, fontSize: 12, color: K.green });
  T(s, [{ text: "Rule: ", options: { bold: true } }, { text: "if a confirmed obstacle vanishes while the car is closing, keep it and count its distance down at the last closing speed." }], { x: 0.5, y: 1.15, w: 9.0, h: 0.5, fontSize: 14 });
  T(s, "Sketch not to scale.", { x: 0.5, y: 4.6, w: 3, h: 0.3, fontSize: 11, color: K.mid, italic: true });
}
{
  const s = content("Health checks: faulty and blocked sensors",
    "Production systems warn the driver when a sensor is dirty or broken, so the prototype does too. An unplugged or broken sensor never produces an echo pulse. A sensor covered by mud or tape keeps seeing the cover itself: a very short reading that never changes, even while the other zones show the car moving. Either way the system goes to DEGRADED, plays the 3 s fault tone and logs which sensor failed.");
  card(s, 0.5, 1.2, 4.35, 1.6, "Faulty or unplugged", "No echo after three triggers in a row. Target R8: flagged within 1 s. Test: pull the wire.", { fill: K.paleSteel, bs: 14 });
  card(s, 5.15, 1.2, 4.35, 1.6, "Blocked (mud, tape)", "The same very short reading for 3 s while other zones see movement. Target R8: flagged within 3 s. Test: tape, mud.", { fill: K.paleAmber, bs: 14 });
  steps(s, [
    "System moves to DEGRADED and plays a 3 s fault tone",
    "The log over USB names the failed sensor",
    "The remaining zones keep warning",
  ], 0.5, 3.2, 9.0, 0.45, 14);
}
{
  const s = content("The small classifier (the machine-learning part)",
    "The report says a small classifier trained on logged runs is compared with the hand-written rules. A sensible way to do it: log every reading with its firing delay over USB, label runs by scene, compute a few features per zone, train a small model on the laptop with scikit-learn, and test it on scenes it never saw. A decision tree is a good candidate because it turns into a few lines of if-else in C and fits easily in the F407's memory. If the rules win, that is still a valid result for the paper.");
  const P = ["Log readings\nover USB", "Label by\nscene", "Features per\nzone", "Train on laptop\n(scikit-learn)", "Run on the\nSTM32"];
  P.forEach((p, i) => {
    box(s, 0.5 + i * 1.85, 1.3, 1.55, 0.95, p, { fill: i === 3 ? K.paleAmber : K.grey, fs: 13 });
    if (i < 4) arrow(s, 0.5 + i * 1.85 + 1.57, 1.77, 0.5 + (i + 1) * 1.85 - 0.02, 1.77, K.ink);
  });
  T(s, "Example features", { x: 0.5, y: 2.6, w: 4, h: 0.3, bold: true, fontSize: 15 });
  steps(s, [
    "Change from the last reading",
    "Spread of the last few readings",
    "Missing echoes in a row",
    "Whether the reading follows our firing delay",
  ], 0.5, 3.0, 4.3, 0.45, 14);
  T(s, "Output classes", { x: 5.2, y: 2.6, w: 4, h: 0.3, bold: true, fontSize: 15 });
  steps(s, ["Real obstacle", "Interference from another sensor", "Blocked sensor", "Low obstacle leaving the beam"], 5.2, 3.0, 4.3, 0.45, 14);
}
{
  const s = content("How the firmware can be split with FreeRTOS",
    "FreeRTOS is a small real-time operating system: it lets the firmware run several tasks with priorities, and switches between them in microseconds. The report names FreeRTOS but not the task split; this is one sensible split you can propose. Timer capture interrupts only store the two timestamps; all maths runs in tasks.");
  const tasks = [
    ["Scan task", "high", "random waits, triggers, slot timing"],
    ["Process task", "high", "distance, checks, tracking, memory"],
    ["Warning task", "medium", "zone FSMs, buzzer, LEDs"],
    ["Health task", "medium", "fault and blockage checks"],
    ["Comms task", "low", "USB logs and settings with CRC"],
  ];
  table(s, [["Task", "Priority", "Job"]].concat(tasks), { x: 0.5, y: 1.2, w: 9.0, colW: [2.0, 1.4, 5.6], fontSize: 14, boldFirst: true });
  T(s, "Timer capture interrupts (TIM1, TIM3) store edge timestamps and hand them to the process task.", { x: 0.5, y: 3.3, w: 9.0, h: 0.6, fontSize: 14, color: K.dark });
}
{
  const s = content("Requirements in one table",
    "Each requirement has a number and a test, which is what the rubric's 'measurable targets' asks for. Memorise R3, R4 and R6; they are the ones tied to the research idea.");
  table(s, [
    ["ID", "Requirement", "Target"],
    ["R1", "Coverage and range", "4 rear + 2 front zones; 75 mm pole, 0.20 to 1.60 m"],
    ["R2", "Accuracy", "±2 cm to 1 m; ±2 % to 1.6 m; 15 to 40 °C"],
    ["R3", "Update rate", "6 Hz per zone; 9 Hz in the closest zone under 0.6 m"],
    ["R4", "False warnings", "below 1 % of scan cycles with the test source firing"],
    ["R5", "Detection", "99 % detected; first warning within 300 ms"],
    ["R6", "Obstacle memory", "0.15 m kerb tracked to 0.30 m within 5 cm"],
    ["R7", "Activation", "rear zones on within 300 ms of selecting reverse"],
    ["R8", "Fault and blockage", "unplugged in 1 s; covered in 3 s"],
    ["R9", "Run-time settings", "over USB, CRC-checked, applied at cycle start"],
    ["R10", "Resources", "CPU 10 %, RAM 64 KB, supply 200 mA"],
  ], { x: 0.5, y: 1.1, w: 9.0, colW: [0.7, 2.4, 5.9], fontSize: 12, boldFirst: true });
  src(s, "Source: report Table 2");
}
{
  const s = content("Feasibility numbers to quote",
    "These are the numbers that show the design works on paper before it is built. 14.6 ms = 2 × 2.5 / 343. CPU load under 1 % because each zone needs only a few dozen floating-point operations per reading at 6 to 9 readings a second on a 168 MHz core.");
  const N = [["14.6 ms", "echo time from 2.5 m"], ["55 ms", "one slot: 15 ms wait + 40 ms listen"], ["6.1 Hz", "updates per zone from a 165 ms cycle"], ["0.17 mm", "distance per 1 µs timer tick"], ["0.05 %", "foreign pulse confirmed by luck"], ["< 1 %", "CPU load on the 168 MHz core"], ["105 mA", "seven HC-SR04 modules"], ["< ₹1,000", "parts beyond the Discovery board"]];
  N.forEach((n, i) => {
    const col = i % 4, row = Math.floor(i / 4);
    stat(s, 0.5 + col * 2.3, 1.25 + row * 1.9, 2.1, n[0], n[1], [K.ink, K.steel, K.orange, K.green][col]);
  });
  src(s, "Source: report Sec. 3.2");
}

// =============== PART 6
sec("Part 6: Research idea and defence");
divider("Part 6", "Research idea and defence", "What the journal paper will claim, how it will be tested, the vocabulary, and the questions to expect.");
{
  const s = content("The research idea",
    "Production sensors and research systems reject other cars' pulses by coding each burst, which needs access to the raw transducer signal (Bosch Gen 6, Elmos chips, Yi et al. with 97.3 % detection at 0.5 m). Random firing times are used in a supplier patent and on robots, but need several readings to confirm. The gap: no measured study gives stock time-only modules the three production functions together. That is the claim of the paper.");
  s.addShape(pres.shapes.ROUNDED_RECTANGLE, { x: 0.5, y: 1.15, w: 9.0, h: 1.25, rectRadius: 0.08, fill: { color: K.paleAmber }, line: { color: K.paleAmber }, objectName: "claim" });
  T(s, "Claim: stock time-only ultrasonic modules, driven by a microcontroller that randomises and remembers its own firing times, can reject another vehicle's pulses, detect blocked sensors and remember low obstacles without coded sensors.", { x: 0.7, y: 1.25, w: 8.6, h: 1.05, fontSize: 15, valign: "middle" });
  card(s, 0.5, 2.65, 2.85, 1.9, "Coded sensors", "Bosch, Elmos, Yi et al. (97.3 % at 0.5 m). Work well, but need the raw transducer signal.", { bs: 13 });
  card(s, 3.57, 2.65, 2.85, 1.9, "Random firing", "Used in a supplier patent and on robots. Needs several readings to confirm.", { bs: 13 });
  card(s, 6.65, 2.65, 2.85, 1.9, "This work", "Stock HC-SR04 modules plus firing-delay check, memory and health checks, measured against production targets.", { fill: K.paleSteel, bs: 13 });
  src(s, "Sources: report Sec. 2 and 6; refs [3], [5], [9], [11], [12]");
}
{
  const s = content("How the paper will prove it",
    "Five firmware versions from sequential firing to the full method let the paper show what each step adds. The report fixes the first and last; the middle steps shown here are a suggested ladder. 30 runs per scene and version allow 95 % confidence intervals: a range that would contain the true value in 95 of 100 repeated experiments. Releasing the data set and firmware lets reviewers check the work.");
  T(s, "Eight test scenes, 30 runs each", { x: 0.5, y: 1.15, w: 4.3, h: 0.3, bold: true, fontSize: 15 });
  steps(s, ["Wall", "Pole", "Kerb", "Angled wall", "Interfering sensor at 0.5 to 2 m", "Covered sensor", "Pulled wire", "Outdoor car park"], 0.5, 1.55, 4.3, 0.42, 14);
  T(s, "Five firmware versions (suggested ladder)", { x: 5.2, y: 1.15, w: 4.3, h: 0.3, bold: true, fontSize: 15 });
  steps(s, ["Sequential firing (baseline)", "Pair firing", "+ random delay and firing-delay check", "+ plausibility, tracking, memory, health", "+ classifier (full method)"], 5.2, 1.55, 4.3, 0.5, 14);
  T(s, "Results with 95 % confidence intervals; data set and firmware released. Targets: IEEE Sensors Journal or IEEE Transactions on Instrumentation and Measurement.", { x: 5.2, y: 4.2, w: 4.3, h: 0.9, fontSize: 13, color: K.dark });
}
const gloss = [
  ["ECU", "Electronic control unit: a small computer in a car that owns one job"],
  ["SDV", "Software-defined vehicle: features and settings change by software, without new hardware"],
  ["AIS-145", "Indian standard that made reverse parking alert compulsory from 2019"],
  ["ISO 17386", "International standard for low-speed manoeuvring aids and their tests"],
  ["ASIL", "Automotive Safety Integrity Level (ISO 26262), A lowest to D highest"],
  ["Time of flight", "Time for sound to reach an object and return"],
  ["Crosstalk", "One sensor picking up another sensor's burst"],
  ["Scan cycle", "One round in which every zone is measured once (165 ms here)"],
  ["Slot", "55 ms window in which one pair of sensors fires and listens"],
  ["Hysteresis", "Different thresholds to enter and leave a stage, to stop flicker"],
  ["FSM", "Finite state machine: always in one state, events cause transitions"],
  ["Alpha-beta filter", "Simple tracker of distance and speed using two correction factors"],
  ["TTC", "Time to contact: distance divided by closing speed"],
  ["Plausibility check", "Rejecting readings that would need impossible motion"],
  ["Microcontroller", "Processor, memory and peripherals on one chip"],
  ["Cortex-M4F", "Arm processor core with DSP instructions and a floating-point unit"],
  ["GPIO", "General-purpose input/output pin"],
  ["Input capture", "Timer copies its count at the instant a pin changes"],
  ["PWM", "Pulse-width modulation: a square wave, used here for the buzzer tone"],
  ["RNG", "Hardware random number generator on the chip"],
  ["CRC", "Check value that detects corrupted data"],
  ["FPU", "Floating-point unit: hardware for decimal maths"],
  ["ISR", "Interrupt service routine: code that runs when hardware signals an event"],
  ["FreeRTOS", "Small real-time operating system that runs tasks by priority"],
  ["HAL / LL", "ST's driver libraries: high-level (HAL) and low-level (LL)"],
  ["ST-LINK", "Programmer and debugger built into the Discovery board"],
  ["DS18B20", "Digital temperature sensor read over a single data wire (1-Wire)"],
  ["Resistor divider", "Two resistors that scale 5 V down to a safe 3.3 V"],
  ["CAN", "Controller Area Network: the two-wire bus joining a car's ECUs"],
  ["Arbitration", "How CAN decides who sends: lowest message ID wins"],
  ["Transceiver", "Chip that converts the MCU's logic signals to CAN bus voltages"],
  ["95 % confidence interval", "Range expected to hold the true value in 95 of 100 repeats"],
];
[0, 1, 2].forEach(g => {
  const s = content("Glossary (" + (g + 1) + " of 3)", "Short definitions of every term used in the report and this deck. Say them in your own words; the guide will notice if you read them.");
  const part = gloss.slice(g * 11, g * 11 + 11);
  table(s, [["Term", "Meaning"]].concat(part), { x: 0.5, y: 1.1, w: 9.0, colW: [2.3, 6.7], fontSize: 12, boldFirst: true });
});
const QA = [
  ["Why not fire all six sensors at once?", "They would hear each other's bursts. Two sensors far apart share a slot, and random delays expose any pulse that is not ours."],
  ["Why not fire one at a time?", "Six × 60 ms is 360 ms; at 5 km/h the car moves 0.5 m before every zone is updated."],
  ["How do you reject another car without coded pulses?", "We change our firing delay every time. A real echo stays put; a foreign pulse moves 17 cm per ms of delay, so it is rejected."],
  ["Why STM32F407 and not Arduino or ESP32?", "It has timer capture, an RNG, an FPU and an on-board debugger, needs no radio, and it is the Cortex-M4 the course teaches."],
  ["Why did you remove CAN?", "It only carried signals the bench had to fake. The button, the DS18B20 and the tracker replace them; a transceiver can be added later."],
  ["How do you know the car is moving without wheel speed?", "The alpha-beta tracker estimates closing speed from successive readings, and 2 m/s sets the plausibility limit."],
  ["How accurate is it, and what limits it?", "The timer resolves 0.17 mm; temperature, the beam and the target limit real accuracy. Target: ±2 cm to 1 m."],
  ["Is the 5 V echo safe for the STM32?", "Each echo line goes through a resistor divider down to 3.3 V."],
  ["What does the seventh HC-SR04 do?", "It fires on its own random timer at the bumper and plays another car's sensor in the interference tests."],
  ["What is new compared with existing work?", "Others need coded sensors and the raw signal. We get interference rejection, blocked-sensor detection and obstacle memory from stock modules."],
];
[0, 1].forEach(g => {
  const s = content("Questions your guide may ask (" + (g + 1) + " of 2)", "Practise answering aloud in one or two sentences, then add a number from the deck. A short answer with one number sounds confident.");
  QA.slice(g * 5, g * 5 + 5).forEach((q, i) => {
    const y = 1.1 + i * 0.82;
    badge(s, g * 5 + i + 1, 0.5, y + 0.05, 0.34);
    T(s, [{ text: q[0], options: { bold: true, breakLine: true } }, { text: q[1] }], { x: 0.98, y, w: 8.5, h: 0.8, fontSize: 13 });
  });
});
{
  const s = pres.addSlide({ masterName: "TITLE_DARK", sectionTitle: section });
  s.addText("Sam, the 60-second version", { placeholder: "title" });
  s.addText("Six stock HC-SR04 sensors on an STM32F407 Discovery act as a park-assist ECU. Pairs fire after random delays in a 165 ms scan cycle, so every zone updates 6 times a second. A reading that moves when the firing delay changes is not real, which rejects other cars' sensors. A tracker, obstacle memory and health checks add what production systems do, and four stages warn the driver.", { placeholder: "body", fontSize: 15 });
  s.addNotes("If you can say this paragraph from memory and answer the ten guide questions, you understand the project well enough to defend it.");
}

(async () => {
  const out = "/home/user/deck/Parking_Assist_Learning_Deck.pptx";
  await pres.writeFile({ fileName: out });
  await applyTheme(out, THEME);
  console.log("written");
})();
