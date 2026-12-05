/* Временная навигация для просмотра docs-html. Заменяется своей системой. */
(function () {
  var script = document.currentScript;
  var root = script.src.replace(/assets\/nav\.js.*$/, "");

  // --- Тема: светлая/тёмная. Хранение — localStorage "rg-theme";
  // без сохранённого выбора — системная prefers-color-scheme. Раннее
  // применение (без мигания) — inline-скрипт в <head> каждой страницы. ---
  var THEME_KEY = "rg-theme";
  function systemTheme() {
    try {
      return window.matchMedia &&
        window.matchMedia("(prefers-color-scheme: dark)").matches ? "dark" : "light";
    } catch (e) { return "light"; }
  }
  function currentTheme() {
    var t = null;
    try { t = window.localStorage.getItem(THEME_KEY); } catch (e) {}
    return (t === "light" || t === "dark") ? t : systemTheme();
  }
  function applyTheme(t) {
    document.documentElement.setAttribute("data-theme", t);
  }
  var themeBtn = null;
  function updateThemeButton() {
    if (themeBtn)
      themeBtn.textContent = currentTheme() === "dark" ? "☀ светлая" : "🌙 тёмная";
  }
  function toggleTheme() {
    var next = currentTheme() === "dark" ? "light" : "dark";
    try { window.localStorage.setItem(THEME_KEY, next); } catch (e) {}
    applyTheme(next);
    updateThemeButton();
    return next;
  }
  window.RgTheme = { current: currentTheme, toggle: toggleTheme, apply: applyTheme };
  applyTheme(currentTheme());

  var NAV = [
    { title: "Главная", href: "index.html" },
    { section: "Основное", items: [
      { title: "Подключение", href: "basics/setup.html" },
      { title: "Что нужно знать", href: "basics/essentials.html" },
      { title: "Точка входа и сборка", href: "basics/entry.html" },
      { title: "Примеры программ", href: "basics/examples.html" },
      { title: "Кроссплатформенность", href: "basics/crossplatform.html" },
      { title: "rgctl (CLI)", href: "basics/rgctl.html" },
      { title: "CI (GitHub Actions)", href: "basics/ci.html" }
    ]},
    { section: "Модули", items: [
      { title: "Обзор модулей", href: "modules/index.html" },
      { title: "Kernel", href: "modules/kernel/index.html", children: [
        { title: "Array / RawArray", href: "modules/kernel/array.html" },
        { title: "String", href: "modules/kernel/string.html" },
        { title: "List (LIST)", href: "modules/kernel/list.html" },
        { title: "vec2 / vec3 / vec4", href: "modules/kernel/vec.html" },
        { title: "Matrix / Matrix3D", href: "modules/kernel/matrix.html" },
        { title: "Buffer", href: "modules/kernel/buffer.html" },
        { title: "Allocator", href: "modules/kernel/allocator.html" },
        { title: "Stream", href: "modules/kernel/stream.html" },
        { title: "IOstream", href: "modules/kernel/iostream.html" },
        { title: "File (fstream)", href: "modules/kernel/fstream.html" },
        { title: "Files / Folder", href: "modules/kernel/files.html" },
        { title: "Converter", href: "modules/kernel/convert.html" },
        { title: "Decode (itos/itoa)", href: "modules/kernel/decode.html" },
        { title: "Debug / RG_LOG_*", href: "modules/kernel/debug.html" },
        { title: "LogPost", href: "modules/kernel/logpost.html" },
        { title: "Console / цвета", href: "modules/kernel/console.html" },
        { title: "SysTime", href: "modules/kernel/systime.html" },
        { title: "Util / Flags", href: "modules/kernel/util.html" },
        { title: "CharTraits / SourceLocation", href: "modules/kernel/char_traits.html" },
        { title: "Algo — алгоритмы", href: "modules/kernel/algo.html" },
        { title: "Meta / Meta_Parser", href: "modules/kernel/meta.html" },
        { title: "Моды", href: "modules/kernel/mods.html" },
        { title: "Сервисы ядра", href: "modules/kernel/services.html" },
        { title: "Потоки", href: "modules/kernel/threading.html" },
        { title: "FormatToN (формат)", href: "modules/kernel/format.html" },
        { title: "OutStream / InStream", href: "modules/kernel/console_stream.html" },
        { title: "Action (callable)", href: "modules/kernel/action.html" },
        { title: "initializer_list", href: "modules/kernel/initializer_list.html" },
        { title: "Умные указатели", href: "modules/kernel/pointer.html" },
        { title: "Map", href: "modules/kernel/map.html" }
      ]},
      { title: "Graphics", href: "modules/graphics/index.html", children: [
        { title: "Математика (mat4)", href: "modules/graphics/math.html" },
        { title: "Универсальный API", href: "modules/graphics/backend-api.html" },
        { title: "OpenGL", href: "modules/graphics/opengl.html" },
        { title: "Vulkan", href: "modules/graphics/vulkan.html" },
        { title: "DirectX", href: "modules/graphics/directx.html" },
        { title: "Платформы (X11/Wayland/Android)", href: "modules/graphics/platforms.html" },
        { title: "Объекты и Renderer", href: "modules/graphics/objects.html" }
      ]},
      { title: "Sound", href: "modules/sound/index.html", children: [
        { title: "Бэкенды (ALSA/WASAPI/AAudio)", href: "modules/sound/backends.html" },
        { title: "Микшер и устройство", href: "modules/sound/mixer.html" },
        { title: "DSP (фильтры/эффекты/HRTF)", href: "modules/sound/dsp.html" },
        { title: "Эффекты", href: "modules/sound/effects.html" },
        { title: "Сущности и сцена", href: "modules/sound/entities.html" },
        { title: "Форматы (WAV/OGG/MP3/FLAC/MIDI/SF2)", href: "modules/sound/formats.html" }
      ]},
      { title: "Entity", href: "modules/entity/index.html" },
      { title: "Audio (старый план)", href: "modules/audio/index.html" },
      { title: "Net", href: "modules/net/index.html" },
      { title: "Neural", href: "modules/neural/index.html" },
      { title: "Tokenize", href: "modules/tokenize/index.html" },
      { title: "WebCore", href: "modules/webcore/index.html" }
    ]}
  ];

  var here = location.pathname.replace(/\\/g, "/");
  function isActive(href) {
    return here.endsWith("/" + href) || here.endsWith(href);
  }

  function renderItems(items) {
    var ul = document.createElement("ul");
    items.forEach(function (it) {
      var li = document.createElement("li");
      if (it.children) {
        var det = document.createElement("details");
        var sum = document.createElement("summary");
        var a0 = document.createElement("a");
        a0.href = root + it.href;
        a0.textContent = it.title;
        sum.appendChild(a0);
        det.appendChild(sum);
        det.appendChild(renderItems(it.children));
        if (isActive(it.href) || it.children.some(function (c) { return isActive(c.href); })) {
          det.open = true;
          if (isActive(it.href)) li.className = "active";
        }
        li.appendChild(det);
      } else {
        var a = document.createElement("a");
        a.href = root + it.href;
        a.textContent = it.title;
        li.appendChild(a);
        if (isActive(it.href)) li.className = "active";
      }
      ul.appendChild(li);
    });
    return ul;
  }

  var nav = document.getElementById("rg-nav");
  if (nav) {
    var t = document.createElement("div");
    t.className = "nav-title";
    t.innerHTML = "Rinegine <span class='badge wip'>wip</span>";
    themeBtn = document.createElement("button");
    themeBtn.id = "rg-theme-toggle";
    themeBtn.type = "button";
    themeBtn.title = "Переключить светлую/тёмную тему";
    themeBtn.addEventListener("click", toggleTheme);
    t.appendChild(themeBtn);
    updateThemeButton();
    nav.appendChild(t);
    NAV.forEach(function (entry) {
      if (entry.section) {
        var s = document.createElement("div");
        s.className = "nav-section";
        s.textContent = entry.section;
        nav.appendChild(s);
        nav.appendChild(renderItems(entry.items));
      } else {
        nav.appendChild(renderItems([entry]));
      }
    });
  }

  var crumbs = document.getElementById("rg-crumbs");
  if (crumbs) {
    var rel = here.split("/docs-html/")[1] || "index.html";
    var parts = rel.split("/");
    var acc = [];
    var html = "<a href='" + root + "index.html'>docs-html</a>";
    for (var i = 0; i < parts.length - 1; i++) {
      acc.push(parts[i]);
      html += " / <a href='" + root + acc.join("/") + "/index.html'>" + parts[i] + "</a>";
    }
    html += " / " + parts[parts.length - 1];
    crumbs.innerHTML = html;
  }

  window.copyClickableText = function (el) {
    var clone = el.cloneNode(true);
    var tip = clone.querySelector(".click-tooltip");
    if (tip) tip.remove();
    var text = clone.textContent.replace(/^\s+|\s+$/g, "");
    function done() {
      el.classList.add("copied");
      var tipEl = el.querySelector(".click-tooltip");
      if (tipEl) {
        var old = tipEl.textContent;
        tipEl.textContent = "Скопировано!";
        setTimeout(function () { tipEl.textContent = old; el.classList.remove("copied"); }, 1200);
      }
    }
    if (navigator.clipboard && navigator.clipboard.writeText) {
      navigator.clipboard.writeText(text).then(done, function () { fallback(); });
    } else { fallback(); }
    function fallback() {
      var ta = document.createElement("textarea");
      ta.value = text;
      document.body.appendChild(ta);
      ta.select();
      try { document.execCommand("copy"); done(); } catch (e) {}
      ta.remove();
    }
  };
})();
