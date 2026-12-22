// The theme picker (the program's own themes, themes.json) and the turning disk of the start page.
(function () {
  "use strict";
  var root = document.documentElement, pick = document.getElementById("theme"), canvas = document.getElementById("disk");
  var base = document.body.dataset.root, redraw = function () {};

  function remember(name) { try { localStorage.setItem("mousiki-theme", name); } catch (e) { /* private window: not kept */ } }
  function remembered() { try { return localStorage.getItem("mousiki-theme"); } catch (e) { return null; } }

  fetch(base + "themes.json").then(function (r) { return r.json(); }).then(function (themes) {
    function apply(name) {
      for (var k in themes[name]) root.style.setProperty("--" + k, themes[name][k]);
      redraw();
    }
    Object.keys(themes).forEach(function (name) { pick.add(new Option(name, name)); });
    var start = remembered();
    pick.value = themes[start] ? start : "Vaporwave";
    apply(pick.value);
    pick.addEventListener("change", function () { apply(pick.value); remember(pick.value); });
    pick.closest("label").hidden = false;
  }).catch(function () { /* the colours of style.css stay */ });

  if (!canvas) return;
  var ctx = canvas.getContext("2d"), N = 47, cell = canvas.width / N, angle = 0.6, last = 0;
  var button = document.getElementById("play"), playing = !matchMedia("(prefers-reduced-motion: reduce)").matches;

  // the disk as the program draws it: a grid of dots, a gradient from top to bottom, two gaps that turn
  redraw = function () {
    var css = getComputedStyle(root), g = ctx.createLinearGradient(0, 0, 0, canvas.height);
    g.addColorStop(0, css.getPropertyValue("--d1").trim());
    g.addColorStop(1, css.getPropertyValue("--d2").trim());
    ctx.clearRect(0, 0, canvas.width, canvas.height);
    ctx.fillStyle = g;
    for (var y = 0; y < N; y++) for (var x = 0; x < N; x++) {
      var dx = x - (N - 1) / 2, dy = y - (N - 1) / 2, r = Math.hypot(dx, dy) / (N / 2);
      if (r > 1 || r < 0.2 || (r > 0.36 && r < 0.42)) continue;
      var a = Math.atan2(dy, dx) - angle;
      if (r > 0.42 && Math.abs(Math.sin(a)) < 0.09) continue;
      ctx.fillRect(x * cell + cell * 0.2, y * cell + cell * 0.2, cell * 0.6, cell * 0.6);
    }
  };
  function frame(t) {
    if (!playing) return;
    if (t - last > 66) { angle += 0.05; last = t; redraw(); }   // 15 pictures a second, like a terminal
    requestAnimationFrame(frame);
  }
  function label() { button.textContent = playing ? "Pause" : "Play"; }
  button.addEventListener("click", function () { playing = !playing; label(); if (playing) requestAnimationFrame(frame); });
  button.hidden = false;
  label(); redraw();
  if (playing) requestAnimationFrame(frame);
})();
