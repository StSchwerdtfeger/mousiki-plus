// The theme picker (the program's own themes, themes.json), and the disk and the visuals: pictures recorded from the program itself
// (demo.json, tools/record_site_demo.py).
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

  var disk = document.getElementById("disk"), field = document.getElementById("field");
  if (!disk && !field) return;

  // one recorded picture on a canvas: braille is drawn as dots (as the program draws it), everything else as text
  var W = 10, H = 20;
  var DOTS = [[0, 0], [0, 1], [0, 2], [1, 0], [1, 1], [1, 2], [0, 3], [1, 3]];
  function brightness(colour) {
    var n = parseInt(colour.slice(1), 16);
    return isNaN(n) ? 1 : Math.max(n >> 16, (n >> 8) & 255, n & 255) / 255;
  }
  function paint(canvas, scene, index) {
    var ctx = canvas.getContext("2d"), css = getComputedStyle(root);
    var w = scene.cols * W, h = scene.rows * H;
    if (canvas.width !== w || canvas.height !== h) { canvas.width = w; canvas.height = h; }
    ctx.clearRect(0, 0, w, h);
    ctx.font = "16px 'Mousiki Mono', monospace";
    ctx.textBaseline = "top";
    var themed = null;
    if (scene.colours === "theme") {   // the chosen theme's gradient: the disk from top to bottom, the others from left to right
      themed = ctx.createLinearGradient(0, 0, scene.id === "disk" ? 0 : w, scene.id === "disk" ? h : 0);
      themed.addColorStop(0, css.getPropertyValue("--d1").trim());
      themed.addColorStop(1, css.getPropertyValue("--d2").trim());
    }
    var shot = scene.frames[index];
    shot.t.forEach(function (line, y) {
      var chars = Array.from(line), x = 0;
      shot.c[y].forEach(function (run) {
        var fg = scene.palette[run[1]] || "#dcdcdc", bg = scene.palette[run[2]];
        if (fg.charAt(0) !== "#") fg = "#dcdcdc";
        for (var end = x + run[0]; x < end; x++) {
          if (bg && bg.charAt(0) === "#") { ctx.globalAlpha = 1; ctx.fillStyle = bg; ctx.fillRect(x * W, y * H, W, H); }
          var ch = chars[x];
          if (!ch || ch === " ") continue;
          ctx.fillStyle = themed || fg;
          ctx.globalAlpha = themed ? Math.max(0.3, brightness(fg)) : 1;   // (the program's shading stays)
          var code = ch.charCodeAt(0);
          if (code >= 0x2800 && code <= 0x28ff) {
            for (var bit = 0; bit < 8; bit++)
              if ((code - 0x2800) >> bit & 1) ctx.fillRect(x * W + DOTS[bit][0] * 5 + 1, y * H + DOTS[bit][1] * 5 + 1, 3.2, 3.2);
          } else ctx.fillText(ch, x * W, y * H + 2);
        }
      });
    });
    ctx.globalAlpha = 1;
  }

  // plays a scene on a canvas; only while the canvas is on the screen
  function player(canvas) {
    var scene = null, index = 0, last = 0, seen = true;
    if ("IntersectionObserver" in window) new IntersectionObserver(function (e) { seen = e[0].isIntersecting; }).observe(canvas);
    function draw() { if (scene) paint(canvas, scene, index); }
    function tick(t) {
      if (scene && seen && t - last >= 1000 / scene.fps) { last = t; index = (index + 1) % scene.frames.length; draw(); }
      requestAnimationFrame(tick);
    }
    if (!still) requestAnimationFrame(tick);
    redraw.push(draw);
    return { show: function (next) { scene = next; index = next && still ? next.frames.length - 1 : 0; draw(); } };
  }

  // the visuals that are pictures, not text: screenshots of the program
  var PICTURES = [
    { id: "milkdrop", title: "MilkDrop", note: "MilkDrop presets (projectM), here with one of the video effects. Screenshot.", src: "img/milkdrop_with_effect.png" },
    { id: "video", title: "Video with effects", note: "A video in the field, with one of the retro effects. Screenshot.", src: "img/video_effect_1.jpg" },
    { id: "images", title: "Pictures in Kitty / Sixel", note: "In terminals that can show pictures, the oscilloscope, spectrogram and waterfall are drawn as images. Screenshot.", src: "img/waterfall_image.jpg" }
  ];

  fetch(base + "demo.json").then(function (r) { return r.json(); }).then(function (scenes) {
    scenes.forEach(function (scene) {   // (0 = the same picture as the one before)
      for (var i = 1; i < scene.frames.length; i++) if (!scene.frames[i]) scene.frames[i] = scene.frames[i - 1];
    });
    var byId = {};
    scenes.forEach(function (s) { byId[s.id] = s; });
    if (disk && byId.disk) player(disk).show(byId.disk);
    if (!field) return;
    var list = scenes.filter(function (s) { return s.id !== "disk"; }).concat(PICTURES);
    var screen = player(field), picture = document.getElementById("field-picture"), note = document.getElementById("visual-note");
    var box = document.getElementById("visual-list"), at = 0;
    function show(i) {
      at = i;
      var v = list[i], isPicture = !!v.src;
      field.hidden = isPicture;
      picture.hidden = !isPicture;
      if (isPicture) { picture.src = base + v.src; picture.alt = v.title; screen.show(null); }
      else { field.setAttribute("aria-label", v.title); screen.show(v); }
      note.textContent = v.title + ". " + v.note;
      Array.from(box.children).forEach(function (b, n) { b.setAttribute("aria-pressed", String(n === i)); });
    }
    list.forEach(function (v, i) {
      var b = document.createElement("button");
      b.type = "button";
      b.textContent = v.title;
      b.addEventListener("click", function () { show(i); });
      box.appendChild(b);
    });
    document.getElementById("next-visual").addEventListener("click", function () { show((at + 1) % list.length); });
    document.querySelector(".switch").hidden = false;
    show(0);
    if (document.fonts) document.fonts.load("16px 'Mousiki Mono'").then(repaint);
  }).catch(function () { /* opened as a file: the page stays without the moving pictures */ });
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
