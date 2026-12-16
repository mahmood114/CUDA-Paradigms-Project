// Shared by every explainer page: the topic list that builds the sidebar,
// and small drawing helpers. Each page sets <body data-topic="<id>">.
window.Explainers = (function () {
  "use strict";

  // One entry per topic page. The sidebar is built from this list.
  // Pages in the same group appear together under one heading.
  var TOPICS = [
    { id: "chaotic-map", group: "Keystream generators", title: "Chaotic map", theme: "t-chaos" },
    { id: "counter-mode", group: "Keystream generators", title: "Counter mode", theme: "t-ctr" },
    { id: "gpu-race", group: "Keystream generators", title: "Which one fits a GPU", theme: "t-gpu" },
    { id: "headers", group: "How the code is split", title: "Headers", theme: "t-hdr" },
    { id: "cmake", group: "How the code is split", title: "CMake and build", theme: "t-cmake" }
  ];

  var SIZE = 32;
  var PIXELS = SIZE * SIZE;
  var SVGNS = "http://www.w3.org/2000/svg";

  function byId(id) {
    return document.getElementById(id);
  }

  function navLink(href, title, theme, current, extraClass) {
    var a = document.createElement("a");
    a.href = href;
    a.className = "nav-btn" + (theme ? " " + theme : "") + (extraClass ? " " + extraClass : "");
    if (current) a.setAttribute("aria-current", "page");
    if (theme) {
      var dot = document.createElement("span");
      dot.className = "dot";
      a.appendChild(dot);
    }
    a.append(title);
    return a;
  }

  function buildNav() {
    var nav = byId("nav");
    if (!nav) return;
    var here = document.body.dataset.topic || "home";
    nav.appendChild(navLink("index.html", "All topics", null, here === "home", "nav-home"));
    var groups = [];
    TOPICS.forEach(function (t) { if (groups.indexOf(t.group) < 0) groups.push(t.group); });
    groups.forEach(function (group) {
      var heading = document.createElement("p");
      heading.className = "nav-group";
      heading.textContent = group;
      nav.appendChild(heading);
      TOPICS.forEach(function (t) {
        if (t.group === group) nav.appendChild(navLink(t.id + ".html", t.title, t.theme, t.id === here));
      });
    });
  }

  // The 32 x 32 grayscale test image used by every image demo:
  // a gradient, a dark disc, and a white square with a gray centre.
  function makePlaintext() {
    var px = new Uint8Array(PIXELS);
    for (var y = 0; y < SIZE; y++) {
      for (var x = 0; x < SIZE; x++) {
        var v = 70 + x * 4;
        var dx = x - 10.5;
        var dy = y - 11.5;
        if (dx * dx + dy * dy <= 52) v = 18;
        if (x >= 17 && x <= 28 && y >= 16 && y <= 27) v = 238;
        if (x >= 20 && x <= 25 && y >= 19 && y <= 24) v = 150;
        px[y * SIZE + x] = v;
      }
    }
    return px;
  }

  function hex2(v) {
    return (v < 16 ? "0" : "") + v.toString(16);
  }

  // Paints a byte cell in its own gray level, with text that stays readable.
  function shade(el, v) {
    el.style.background = "rgb(" + v + "," + v + "," + v + ")";
    el.style.color = v < 128 ? "#f4f4f2" : "#161615";
  }

  function unshade(el) {
    el.style.background = "";
    el.style.color = "";
  }

  function accentOf(el) {
    return getComputedStyle(el).getPropertyValue("--accent").trim();
  }

  function svgEl(name, attrs, parent) {
    var el = document.createElementNS(SVGNS, name);
    for (var k in attrs) el.setAttribute(k, attrs[k]);
    parent.appendChild(el);
    return el;
  }

  function svgText(parent, x, y, text, anchor, cls) {
    var t = svgEl("text", { x: x, y: y, "text-anchor": anchor, "class": cls || "axis-text" }, parent);
    t.textContent = text;
    return t;
  }

  var scratch = document.createElement("canvas");
  scratch.width = SIZE;
  scratch.height = SIZE;

  // Draws a 32 x 32 grayscale image scaled up without smoothing.
  // mark, if given, outlines a pixel rectangle {x, y, w, h, color}.
  function paintImage(canvas, bytes, mark) {
    var sctx = scratch.getContext("2d");
    var img = sctx.createImageData(SIZE, SIZE);
    for (var i = 0; i < PIXELS; i++) {
      img.data[4 * i] = bytes[i];
      img.data[4 * i + 1] = bytes[i];
      img.data[4 * i + 2] = bytes[i];
      img.data[4 * i + 3] = 255;
    }
    sctx.putImageData(img, 0, 0);
    var ctx = canvas.getContext("2d");
    ctx.imageSmoothingEnabled = false;
    ctx.clearRect(0, 0, canvas.width, canvas.height);
    ctx.drawImage(scratch, 0, 0, canvas.width, canvas.height);
    if (!mark) return;
    var s = canvas.width / SIZE;
    ctx.globalAlpha = 0.35;
    ctx.fillStyle = mark.color;
    ctx.fillRect(mark.x * s, mark.y * s, mark.w * s, mark.h * s);
    ctx.globalAlpha = 1;
    ctx.strokeStyle = mark.color;
    ctx.lineWidth = 3;
    ctx.strokeRect(mark.x * s - 1.5, mark.y * s - 1.5, mark.w * s + 3, mark.h * s + 3);
  }

  buildNav();

  return {
    SIZE: SIZE,
    PIXELS: PIXELS,
    PLAINTEXT: makePlaintext(),
    byId: byId,
    hex2: hex2,
    shade: shade,
    unshade: unshade,
    accentOf: accentOf,
    svgEl: svgEl,
    svgText: svgText,
    paintImage: paintImage
  };
})();
