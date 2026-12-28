// The theme picker (the program's own themes, themes.json) and the turning disk of the start page: pictures recorded from the program
// itself (demo.json, tools/record_site_demo.py).
(function () {
  "use strict";
  var root = document.documentElement, pick = document.getElementById("theme");
  var base = document.body.dataset.root, redraw = [];
  var still = matchMedia("(prefers-reduced-motion: reduce)").matches;
  function remember(name) { try { localStorage.setItem("mousiki-theme", name); } catch (e) { /* private window: not kept */ } }
  function remembered() { try { return localStorage.getItem("mousiki-theme"); } catch (e) { return null; } }
  function repaint() { redraw.forEach(function (f) { f(); }); }
  fetch(base + "themes.json").then(function (r) { return r.json(); }).then(function (themes) {
    function apply(name) {
      for (var k in themes[name]) root.style.setProperty("--" + k, themes[name][k]);
      repaint();
    }
    Object.keys(themes).forEach(function (name) { pick.add(new Option(name, name)); });
    var start = remembered();
    pick.value = themes[start] ? start : "Vaporwave";
    apply(pick.value);
    pick.addEventListener("change", function () { apply(pick.value); remember(pick.value); });
    pick.closest("label").hidden = false;
  }).catch(function () { /* the colours of style.css stay */ });

  var disk = document.getElementById("disk");
  if (!disk) return;

  // braille is drawn as dots, as the program draws it, in the chosen theme's gradient from top to bottom
  var W = 10, H = 20;
  var DOTS = [[0, 0], [0, 1], [0, 2], [1, 0], [1, 1], [1, 2], [0, 3], [1, 3]];
  function paint(scene, index) {
    var ctx = disk.getContext("2d"), css = getComputedStyle(root);
    var w = scene.cols * W, h = scene.rows * H;
    if (disk.width !== w || disk.height !== h) { disk.width = w; disk.height = h; }
    ctx.clearRect(0, 0, w, h);
    var gradient = ctx.createLinearGradient(0, 0, 0, h);
    gradient.addColorStop(0, css.getPropertyValue("--d1").trim());
    gradient.addColorStop(1, css.getPropertyValue("--d2").trim());
    ctx.fillStyle = gradient;
    scene.frames[index].t.forEach(function (line, y) {
      Array.from(line).forEach(function (ch, x) {
        var code = ch.charCodeAt(0);
        if (code < 0x2800 || code > 0x28ff) return;
        for (var bit = 0; bit < 8; bit++)
          if ((code - 0x2800) >> bit & 1) ctx.fillRect(x * W + DOTS[bit][0] * 5 + 1, y * H + DOTS[bit][1] * 5 + 1, 3.2, 3.2);
      });
    });
  }

  fetch(base + "demo.json").then(function (r) { return r.json(); }).then(function (scene) {
    for (var i = 1; i < scene.frames.length; i++) if (!scene.frames[i]) scene.frames[i] = scene.frames[i - 1];   // (0 = as the one before)
    var index = 0, last = 0;
    function draw() { paint(scene, index); }
    function tick(t) {
      if (t - last >= 1000 / scene.fps) { last = t; index = (index + 1) % scene.frames.length; draw(); }
      requestAnimationFrame(tick);
    }
    redraw.push(draw);
    draw();
    if (!still) requestAnimationFrame(tick);
  }).catch(function () { /* opened as a file: the page stays without the disk */ });
})();

// the manual's Contents button: it closes again after a jump, a click elsewhere or ESC
(function () {
  "use strict";
  var toc = document.querySelector("details.contents");
  if (!toc) return;
  toc.addEventListener("click", function (e) { if (e.target.closest("a")) toc.open = false; });
  document.addEventListener("click", function (e) { if (!toc.contains(e.target)) toc.open = false; });
  document.addEventListener("keydown", function (e) { if (e.key === "Escape" && toc.open) { toc.open = false; toc.querySelector("summary").focus(); } });
})();
