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

// the manual's search, beside Contents: fuzzy (typos are forgiven, all words must be found) or a regular expression
(function () {
  "use strict";
  var manual = document.querySelector("article.manual");
  if (!manual) return;
  var LIMIT = 60;

  // what can be found: headings, paragraphs, list items, table rows and code, each with the heading it stands under
  var blocks = [], heading = "", above = [], vocabulary = new Set();
  function words(text) { return text.toLowerCase().match(/[\p{L}\p{N}]+/gu) || []; }
  manual.querySelectorAll("h1, h2, h3, h4, h5, p, li, tr, pre, summary").forEach(function (el) {
    if (el.parentElement.closest("li, tr") && el.tagName === "P") return;   // (found with its list item or row)
    var copy = el.cloneNode(true);
    copy.querySelectorAll("ul, ol").forEach(function (list) { list.remove(); });   // (the items below are found by themselves)
    if (el.tagName === "TR") copy.querySelectorAll("td, th").forEach(function (cell) { cell.append(" "); });
    var text = copy.textContent.replace(/\s+/g, " ").trim();
    copy.querySelectorAll("img[alt]").forEach(function (img) { text += " " + img.alt; });
    var isHeading = /^H\d$/.test(el.tagName);
    if (isHeading) {   // (the headings a place stands under: 5. Queue > Undo clear)
      heading = text;
      above.length = Number(el.tagName[1]) - 1;
      above.push(text);
    }
    if (!text || (above[1] === "Contents")) return;   // (the manual's own list of contents only repeats the headings)
    var own = new Set(words(text)), under = new Set(words(above.join(" ")));
    own.forEach(function (w) { vocabulary.add(w); });
    under.forEach(function (w) { vocabulary.add(w); });
    blocks.push({ el: el, text: text, lower: text.toLowerCase(), heading: heading, isHeading: isHeading, own: own, under: under });
  });

  // the number of typing mistakes between two words (a swap of neighbours counts as one); more than `most`: most + 1
  function distance(a, b, most) {
    if (Math.abs(a.length - b.length) > most) return most + 1;
    var two = null, one = [], row, i, j;
    for (j = 0; j <= b.length; j++) one.push(j);
    for (i = 1; i <= a.length; i++) {
      row = [i];
      var best = i;
      for (j = 1; j <= b.length; j++) {
        var d = Math.min(one[j] + 1, row[j - 1] + 1, one[j - 1] + (a[i - 1] === b[j - 1] ? 0 : 1));
        if (two && j > 1 && a[i - 1] === b[j - 2] && a[i - 2] === b[j - 1]) d = Math.min(d, two[j - 2] + 1);
        row.push(d);
        best = Math.min(best, d);
      }
      if (best > most) return most + 1;
      two = one;
      one = row;
    }
    return one[b.length];
  }

  // every word of the manual that a typed word stands for, with how well it does
  function matches(typed) {
    var found = new Map(), most = typed.length < 4 ? 0 : typed.length < 8 ? 1 : 2;
    vocabulary.forEach(function (w) {
      var score = 0;
      if (w === typed) score = 10;
      else if (w.startsWith(typed)) score = 8;
      else if (typed.length > 2 && w.includes(typed)) score = 6;
      else if (most) {
        var d = Math.min(distance(typed, w, most), w.length > typed.length ? distance(typed, w.slice(0, typed.length), most) : most + 1);
        if (d <= most) score = 5 - d;
      }
      if (score) found.set(w, score);
    });
    return found;
  }

  function fuzzy(query) {
    var typed = words(query);
    if (!typed.length) {   // only signs, such as a key: "[" or "!"
      return blocks.filter(function (b) { return b.lower.includes(query.toLowerCase()); }).map(function (b) {
        var at = b.lower.indexOf(query.toLowerCase());
        return { block: b, score: b.isHeading ? 2 : 1, from: at, to: at + query.length };
      });
    }
    var sets = typed.map(matches), phrase = query.toLowerCase().trim(), out = [];
    blocks.forEach(function (b) {
      var total = 0, inOwn = false, mark = "";
      for (var i = 0; i < sets.length; i++) {
        var best = 0, word = "";
        b.own.forEach(function (w) { var s = sets[i].get(w) || 0; if (s > best) { best = s; word = w; } });
        if (best) { inOwn = true; mark = mark || word; }
        else b.under.forEach(function (w) { best = Math.max(best, (sets[i].get(w) || 0) / 2); });   // (in the heading above it)
        if (!best) return;
        total += best;
      }
      if (!inOwn) return;
      var at = b.lower.indexOf(phrase), length = phrase.length;
      if (at < 0) { at = b.lower.indexOf(mark); length = mark.length; }
      else total += 20;
      out.push({ block: b, score: total / sets.length + (b.isHeading ? 8 : 0) + (b.lower.includes(phrase) ? 10 : 0), from: at, to: at + length });
    });
    return out.sort(function (a, b) { return b.score - a.score; });   // (equal ones stay in the manual's order)
  }

  function regex(query) {
    var re = new RegExp(query, "iu"), out = [];
    blocks.forEach(function (b) {
      var m = re.exec(b.text);
      if (m && m[0]) out.push({ block: b, from: m.index, to: m.index + m[0].length });
    });
    return out;
  }

  var box = document.createElement("details");
  box.className = "search";
  box.innerHTML = '<summary>Search</summary><div role="search"><input type="search" aria-label="Search the manual" autocomplete="off" spellcheck="false">' +
    '<div class="modes" role="group" aria-label="Kind of search"><button type="button" data-mode="fuzzy" aria-pressed="true">Fuzzy</button>' +
    '<button type="button" data-mode="regex" aria-pressed="false">Regex</button></div><p class="dim" aria-live="polite"></p><ol></ol></div>';
  document.body.appendChild(box);
  var input = box.querySelector("input"), count = box.querySelector("p"), list = box.querySelector("ol"), mode = "fuzzy", hit = null, timer = 0;

  function snippet(item, r) {
    var text = r.block.text, start = Math.max(0, r.from - 50), end = Math.min(text.length, Math.max(r.to, 0) + 90);
    if (r.from < 0) { item.append(text.slice(0, 140) + (text.length > 140 ? " …" : "")); return; }
    var mark = document.createElement("mark");
    mark.textContent = text.slice(r.from, r.to);
    item.append((start ? "… " : "") + text.slice(start, r.from), mark, text.slice(r.to, end) + (end < text.length ? " …" : ""));
  }

  function go(el) {
    box.open = false;
    for (var p = el.closest("details"); p; p = p.parentElement.closest("details")) p.open = true;
    if (hit) hit.classList.remove("found");
    hit = el;
    el.classList.add("found");
    el.scrollIntoView({ block: "center" });
  }

  function search() {
    var query = input.value.trim(), found = [];
    list.textContent = "";
    count.textContent = mode === "regex" ? "A regular expression, upper and lower case alike, e.g. SHIFT\\+[a-e]" : "Typos are forgiven; all words must be found.";
    if (!query) return;
    try { found = mode === "regex" ? regex(query) : fuzzy(query); }
    catch (e) { count.textContent = "Not a valid regular expression."; return; }
    count.textContent = found.length ? (found.length > LIMIT ? "The first " + LIMIT + " of " + found.length : found.length) + (found.length === 1 ? " result" : " results") : "Nothing found.";
    found.slice(0, LIMIT).forEach(function (r) {
      var row = document.createElement("li"), button = document.createElement("button"), where = document.createElement("b"), line = document.createElement("span");
      button.type = "button";
      where.textContent = r.block.heading;
      snippet(line, r);
      button.append(where, line);
      button.addEventListener("click", function () { go(r.block.el); });
      row.appendChild(button);
      list.appendChild(row);
    });
  }

  input.addEventListener("input", function () { clearTimeout(timer); timer = setTimeout(search, 120); });
  input.addEventListener("keydown", function (e) {
    if (e.key === "Enter") { clearTimeout(timer); search(); var first = list.querySelector("button"); if (first) first.click(); }
    if (e.key === "ArrowDown") { e.preventDefault(); var next = list.querySelector("button"); if (next) next.focus(); }
  });
  list.addEventListener("keydown", function (e) {
    if (e.key !== "ArrowDown" && e.key !== "ArrowUp") return;
    e.preventDefault();
    var row = document.activeElement.parentElement;
    var other = e.key === "ArrowDown" ? row.nextElementSibling : row.previousElementSibling;
    if (other) other.querySelector("button").focus();
    else if (e.key === "ArrowUp") input.focus();
  });
  box.querySelectorAll("[data-mode]").forEach(function (b) {
    b.addEventListener("click", function () {
      mode = b.dataset.mode;
      box.querySelectorAll("[data-mode]").forEach(function (o) { o.setAttribute("aria-pressed", String(o === b)); });
      search();
      input.focus();
    });
  });
  box.addEventListener("toggle", function () {
    if (!box.open) return;
    var contents = document.querySelector("details.contents");
    if (contents) contents.open = false;
    input.focus();
    input.select();
  });
  document.addEventListener("click", function (e) { if (!box.contains(e.target)) box.open = false; });
  document.addEventListener("keydown", function (e) {
    if (e.key === "Escape" && box.open) { box.open = false; box.querySelector("summary").focus(); }
    else if (e.key === "/" && !box.open && !/^(INPUT|SELECT|TEXTAREA)$/.test(document.activeElement.tagName)) { e.preventDefault(); box.open = true; }
  });
  search();
})();
