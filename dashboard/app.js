(function () {
  "use strict";

  var catalog = Array.isArray(window.SPIKE_FACE_CATALOG) ? window.SPIKE_FACE_CATALOG : [];
  var storageKeys = {
    custom: "spike.customFaces.v1",
    favorites: "spike.favorites.v1",
    deviceUrl: "spike.deviceUrl.v1"
  };
  var categories = [
    ["all", "Todas"],
    ["positive", "Positivas"],
    ["attention", "Atenção"],
    ["negative", "Reações"],
    ["special", "Especiais"],
    ["custom", "Personalizadas"],
    ["favorites", "Favoritas"]
  ];
  var allowedEyes = new Set(["round", "star", "wide", "half", "side", "closed", "heart", "happy", "narrow", "sleepy", "angry", "wink", "sad", "uneven", "spiral", "dollar", "glitch", "robot", "focus", "dot"]);
  var allowedMouths = new Set(["smile", "grin", "open", "biglaugh", "small", "smirk", "laugh", "flat", "frown", "droop", "zigzag", "wavy", "gasp", "yawn", "tongue", "robot"]);
  var allowedBrows = new Set(["happy", "flat", "up", "soft", "slant", "sad", "angry", "none", "worried"]);

  var $ = function (id) { return document.getElementById(id); };
  var controls = {
    eyeSize: $("eye-size"),
    gazeX: $("gaze-x"),
    gazeY: $("gaze-y"),
    mouthOpen: $("mouth-open")
  };
  var canvases = [$("face-preview"), $("detail-canvas")];
  var customFaces = readStore(storageKeys.custom, []).map(normalizeStoredFace).filter(Boolean);
  var favorites = new Set(readStore(storageKeys.favorites, []).filter(function (id) { return typeof id === "string"; }));
  var faces = catalog.concat(customFaces);
  var selected = faces.find(function (face) { return face.id === "happy"; }) || faces[0] || null;
  var category = "all";
  var connected = false;
  var deviceStatus = null;
  var deviceBaseUrl = readStore(storageKeys.deviceUrl, "http://spike.local");
  var sendingFace = false;
  var toastTimer = 0;
  var requestToken = 0;
  var cardRenderers = [];
  var reducedMotion = !!(window.matchMedia && window.matchMedia("(prefers-reduced-motion: reduce)").matches);
  var motionStart = nowMs();
  var motionFrame = 0;
  var lastGridFrame = 0;
  var blinkKick = Number.NEGATIVE_INFINITY;
  var GRID_FRAME_MS = 110;

  function readStore(key, fallback) {
    try {
      var raw = localStorage.getItem(key);
      return raw ? JSON.parse(raw) : fallback;
    } catch (error) {
      return fallback;
    }
  }

  function writeStore(key, value) {
    try {
      localStorage.setItem(key, JSON.stringify(value));
      return true;
    } catch (error) {
      return false;
    }
  }

  function clamp(value, min, max, fallback) {
    var n = Number(value);
    return Number.isFinite(n) ? Math.min(max, Math.max(min, n)) : fallback;
  }

  function normalizeStoredFace(face) {
    if (!face || typeof face !== "object" || typeof face.name !== "string") return null;
    if (!allowedEyes.has(face.eyes) || !allowedMouths.has(face.mouth) || !allowedBrows.has(face.brows)) return null;
    var name = face.name.trim().slice(0, 48);
    if (!name) return null;
    return {
      id: typeof face.id === "string" && /^custom-[a-z0-9-]+$/i.test(face.id) ? face.id : makeCustomId(),
      name: name,
      category: "custom",
      categoryLabel: "Personalizadas",
      eyes: face.eyes,
      mouth: face.mouth,
      brows: face.brows,
      animation: typeof face.animation === "string" ? face.animation.slice(0, 32) : "idle",
      priority: clamp(face.priority, 0, 3, 1),
      durationMs: clamp(face.durationMs, 100, 10000, 1500),
      canvas: { width: 128, height: 64 },
      custom: true,
      manual: true,
      automatic: false,
      eyeScale: clamp(face.eyeScale, 0.7, 1.25, 1),
      gazeX: clamp(face.gazeX, -8, 8, 0),
      gazeY: clamp(face.gazeY, -6, 6, 0),
      mouthOpen: clamp(face.mouthOpen, 0, 10, 0)
    };
  }

  function makeCustomId() {
    return "custom-" + Date.now().toString(36) + "-" + Math.random().toString(36).slice(2, 7);
  }

  function showToast(message) {
    var toast = $("toast");
    toast.textContent = message;
    toast.classList.add("show");
    window.clearTimeout(toastTimer);
    toastTimer = window.setTimeout(function () { toast.classList.remove("show"); }, 2400);
  }

  function editorValues() {
    return {
      eyeScale: Number(controls.eyeSize.value) / 100,
      gazeX: Number(controls.gazeX.value),
      gazeY: Number(controls.gazeY.value),
      mouthOpen: Number(controls.mouthOpen.value)
    };
  }

  function loadEditor(face) {
    var values = face && face.custom ? face : { eyeScale: 1, gazeX: 0, gazeY: 0, mouthOpen: 0 };
    controls.eyeSize.value = String(Math.round(clamp(values.eyeScale, 0.7, 1.25, 1) * 100));
    controls.gazeX.value = String(clamp(values.gazeX, -8, 8, 0));
    controls.gazeY.value = String(clamp(values.gazeY, -6, 6, 0));
    controls.mouthOpen.value = String(clamp(values.mouthOpen, 0, 10, 0));
  }

  function faceOverrides(face) {
    return face && face.custom ? {
      eyeScale: face.eyeScale,
      gazeX: face.gazeX,
      gazeY: face.gazeY,
      mouthOpen: face.mouthOpen
    } : null;
  }

  function ellipse(ctx, x, y, rx, ry, fill) {
    ctx.beginPath();
    ctx.ellipse(x, y, Math.max(1, rx), Math.max(1, ry), 0, 0, Math.PI * 2);
    ctx.fillStyle = fill;
    ctx.fill();
  }

  function eyeShape(ctx, x, y, w, h, type, side, gx, gy, blink, spin) {
    var closed = blink > 0.45 || type === "closed" || (type === "wink" && side === 1);
    if (closed) {
      ctx.beginPath();
      ctx.moveTo(x - w / 2, y + 2);
      ctx.quadraticCurveTo(x, y + 5 + (type === "happy" ? -2 : 0), x + w / 2, y + 2);
      ctx.strokeStyle = "#f5fff4";
      ctx.lineWidth = 2.5;
      ctx.lineCap = "round";
      ctx.stroke();
      return;
    }

    if (type === "happy") {
      ctx.beginPath();
      ctx.moveTo(x - w / 2, y + 2);
      ctx.quadraticCurveTo(x, y - h / 2, x + w / 2, y + 2);
      ctx.quadraticCurveTo(x, y + h / 2, x - w / 2, y + 2);
      ctx.fillStyle = "#f5fff4";
      ctx.fill();
      ellipse(ctx, x + gx * 0.3, y + gy * 0.3, 2, 2, "#07100b");
      return;
    }

    if (["half", "sleepy", "narrow", "angry", "focus", "sad"].indexOf(type) >= 0) {
      var ratios = { half: 0.68, sleepy: 0.55, narrow: 0.62, angry: 0.72, focus: 0.58, sad: 0.78 };
      h *= ratios[type] || 1;
      if (type === "sad") y += 2;
    }
    if (type === "uneven" && side === 1) { h *= 0.63; y += 2; }
    if (type === "wide") h *= 1.25;
    if (type === "dot") {
      ellipse(ctx, x, y, 6, 6, "#f5fff4");
      ellipse(ctx, x + gx * 0.5, y + gy * 0.5, 2, 2, "#07100b");
      return;
    }
    if (type === "robot") {
      ctx.fillStyle = "#f5fff4";
      ctx.fillRect(x - w / 2, y - h / 2, w, h);
      ctx.fillStyle = "#07100b";
      ctx.fillRect(x - 2 + gx / 2, y - 3 + gy / 2, 4, 6);
      return;
    }
    if (type === "glitch") {
      ctx.fillStyle = "#f5fff4";
      ctx.fillRect(x - w / 2, y - h / 2, w * 0.8, h * 0.4);
      ctx.fillRect(x - w * 0.15, y - h * 0.05, w * 0.9, h * 0.42);
      ellipse(ctx, x + gx, y + gy, 3, 3, "#07100b");
      return;
    }

    ellipse(ctx, x, y, w / 2, h / 2, "#f5fff4");
    if (type === "heart" || type === "star" || type === "dollar") {
      drawSpecialPupil(ctx, x + gx * 0.35, y + gy * 0.35, type);
      return;
    }
    if (type === "spiral") {
      ctx.beginPath();
      for (var i = 0; i < 30; i++) {
        var a = i * 0.42 + (spin || 0);
        var r = 0.2 + i * 0.07;
        var px = x + gx * 0.3 + Math.cos(a) * r;
        var py = y + gy * 0.3 + Math.sin(a) * r;
        if (i === 0) ctx.moveTo(px, py); else ctx.lineTo(px, py);
      }
      ctx.strokeStyle = "#07100b";
      ctx.lineWidth = 1.4;
      ctx.stroke();
      return;
    }

    var pupilY = y + gy * 0.35;
    var pupilX = x + gx * 0.45;
    if (type === "side") pupilX += side === 0 ? -3 : 3;
    ellipse(ctx, pupilX, pupilY, Math.max(2, w * 0.18), Math.max(3, h * 0.25), "#07100b");
    ellipse(ctx, pupilX - 1, pupilY - 2, 1.1, 1.1, "#f5fff4");
    if (type === "sad" && side === 0) {
      ctx.beginPath(); ctx.moveTo(x + w * 0.32, y + 2); ctx.lineTo(x + w * 0.46, y + 10); ctx.lineTo(x + w * 0.27, y + 8);
      ctx.fillStyle = "#f5fff4"; ctx.fill();
    }
    if (type === "half" || type === "sleepy") {
      ctx.fillStyle = "#07100b";
      ctx.fillRect(x - w / 2 - 1, y - h / 2 - 1, w + 2, h * 0.38);
    }
  }

  function drawSpecialPupil(ctx, x, y, type) {
    if (type === "dollar") {
      ctx.fillStyle = "#07100b"; ctx.font = "bold 15px monospace"; ctx.textAlign = "center"; ctx.textBaseline = "middle"; ctx.fillText("$", x, y + 1); return;
    }
    if (type === "heart") {
      ctx.beginPath(); ctx.moveTo(x, y + 4); ctx.bezierCurveTo(x - 8, y - 1, x - 5, y - 7, x, y - 3); ctx.bezierCurveTo(x + 5, y - 7, x + 8, y - 1, x, y + 4); ctx.fillStyle = "#07100b"; ctx.fill(); return;
    }
    ctx.beginPath();
    for (var i = 0; i < 10; i++) {
      var a = -Math.PI / 2 + i * Math.PI / 5;
      var r = i % 2 === 0 ? 5 : 2.3;
      var px = x + Math.cos(a) * r;
      var py = y + Math.sin(a) * r;
      if (i === 0) ctx.moveTo(px, py); else ctx.lineTo(px, py);
    }
    ctx.closePath(); ctx.fillStyle = "#07100b"; ctx.fill();
  }

  function drawBrow(ctx, x, y, w, type, side) {
    if (type === "none") return;
    ctx.beginPath();
    if (type === "angry" || type === "slant" || type === "worried") {
      ctx.moveTo(x - w / 2, y + (side === 0 ? 2 : -2)); ctx.lineTo(x + w / 2, y + (side === 0 ? -2 : 2));
    } else if (type === "sad") {
      ctx.moveTo(x - w / 2, y - 2); ctx.lineTo(x + w / 2, y + 2);
    } else if (type === "happy" || type === "up") {
      ctx.moveTo(x - w / 2, y + 1); ctx.quadraticCurveTo(x, y - 5, x + w / 2, y + 1);
    } else if (type === "soft") {
      ctx.moveTo(x - w / 2, y); ctx.quadraticCurveTo(x, y - 3, x + w / 2, y);
    } else {
      ctx.moveTo(x - w / 2, y); ctx.lineTo(x + w / 2, y);
    }
    ctx.strokeStyle = "#f5fff4"; ctx.lineWidth = 1.8; ctx.lineCap = "round"; ctx.stroke();
  }

  function drawMouth(ctx, type, open) {
    var cx = 64, y = 49, amount = open || 0;
    if (amount > 0) {
      ellipse(ctx, cx, y, 4 + amount * 0.45, 1.5 + amount * 0.48, "#f5fff4");
      ellipse(ctx, cx, y, 2.5 + amount * 0.25, 1 + amount * 0.24, "#07100b");
      return;
    }
    ctx.beginPath(); ctx.strokeStyle = "#f5fff4"; ctx.fillStyle = "#f5fff4"; ctx.lineWidth = 2; ctx.lineCap = "round";
    if (["smile", "grin", "laugh", "biglaugh", "smirk", "tongue"].indexOf(type) >= 0) {
      ctx.moveTo(type === "smirk" ? 55 : 54, y);
      ctx.quadraticCurveTo(type === "smirk" ? 65 : 64, y + (type === "biglaugh" ? 13 : 8), type === "smirk" ? 74 : 74, y + (type === "smirk" ? -1 : 0)); ctx.stroke();
      if (type === "grin") { ctx.beginPath(); ctx.moveTo(56, 50); ctx.lineTo(72, 50); ctx.stroke(); }
      if (type === "laugh" || type === "biglaugh") { ellipse(ctx, cx, y + 3, type === "biglaugh" ? 8 : 6, type === "biglaugh" ? 6 : 4, "#f5fff4"); ellipse(ctx, cx, y + 2, type === "biglaugh" ? 5 : 3.5, type === "biglaugh" ? 3 : 2, "#07100b"); }
      if (type === "tongue") { ellipse(ctx, cx + 2, y + 5, 3, 3, "#f5fff4"); ctx.beginPath(); ctx.moveTo(cx + 2, y + 4); ctx.lineTo(cx + 2, y + 7); ctx.strokeStyle = "#07100b"; ctx.lineWidth = 0.8; ctx.stroke(); }
    } else if (type === "frown" || type === "droop") {
      ctx.moveTo(54, y + 4); ctx.quadraticCurveTo(64, y - 5, 74, y + 4); ctx.stroke();
    } else if (type === "open" || type === "gasp" || type === "yawn") {
      ellipse(ctx, cx, y, type === "yawn" ? 6 : 4.5, type === "yawn" ? 7 : 5, "#f5fff4"); ellipse(ctx, cx, y - 1, 2.5, 2.5, "#07100b");
    } else if (type === "wavy" || type === "zigzag") {
      ctx.moveTo(53, y + 1); ctx.lineTo(58, y - 1); ctx.lineTo(63, y + 2); ctx.lineTo(68, y - 1); ctx.lineTo(74, y + 1); ctx.stroke();
    } else if (type === "robot") {
      ctx.fillRect(58, y - 2, 12, 4);
    } else if (type === "small") {
      ctx.moveTo(61, y); ctx.lineTo(67, y); ctx.stroke();
    } else if (type === "flat") {
      ctx.moveTo(57, y); ctx.lineTo(71, y); ctx.stroke();
    } else {
      ctx.moveTo(55, y); ctx.quadraticCurveTo(64, y + 5, 73, y); ctx.stroke();
    }
  }

  function nowMs() {
    return (window.performance && typeof window.performance.now === "function") ? window.performance.now() : Date.now();
  }

  function seedOf(text) {
    var h = 0;
    for (var i = 0; i < text.length; i++) h = (h * 31 + text.charCodeAt(i)) >>> 0;
    return h;
  }

  function blinkAmount(ms, duration) {
    if (!(duration > 0) || ms < 0 || ms > duration) return 0;
    var half = duration / 2;
    return ms < half ? ms / half : (duration - ms) / half;
  }

  function emptyFrame() {
    return { blink: 0, blinkR: 0, gx: 0, gy: 0, dx: 0, dy: 0, scale: 1, rot: 0, mouth: 0,
      spin: 0, glitchL: 0, glitchR: 0, tear: -1, battery: 1, blush: 0, load: 0 };
  }

  function normalizeFrame(value) {
    if (typeof value === "number") {
      var f = emptyFrame();
      f.blink = f.blinkR = Math.max(0, Math.min(1, value));
      return f;
    }
    return value || emptyFrame();
  }

  // Calcula o quadro de movimento de uma carinha no instante t (ms desde o início).
  // Toda carinha respira e pisca; a animação do catálogo acrescenta o seu traço.
  function frameFor(face, t) {
    var anim = face && face.animation ? face.animation : "idle";
    var dur = face && Number.isFinite(face.durationMs) && face.durationMs > 0 ? face.durationMs : 1500;
    var seed = seedOf(face && face.id ? face.id : "neutral");
    var amp = reducedMotion ? 0.4 : 1;
    var f = emptyFrame();
    f.dy = Math.sin((t + (seed % 977)) / 900) * 0.6 * amp;
    f.spin = t / 900;
    f.load = ((t + (seed % 600)) % 1200) / 1200;

    // Piscada automática presente em todas as carinhas
    var period = 2600 + (seed % 1500), blinkMs = 170, secondBlink = -1;
    if (anim === "blink") period = Math.max(900, dur);
    else if (anim === "double_blink") { period = Math.max(1100, dur); secondBlink = period * 0.42; }
    else if (anim === "heavy_blink") { period = Math.max(950, dur * 0.75); blinkMs = 320; }
    else if (anim === "slow_blink") { period = Math.max(1400, dur); blinkMs = 560; }
    else if (anim === "wink") period = Math.max(1300, dur);
    var phase = (t + (seed % 613)) % period;
    var b = blinkAmount(phase, blinkMs);
    if (secondBlink >= 0) b = Math.max(b, blinkAmount(phase - secondBlink, blinkMs));
    f.blink = f.blinkR = b;

    switch (anim) {
      case "idle":
        f.gx = Math.sin(t / 2300 + seed) * 1.4 * amp; f.gy = Math.cos(t / 1900) * 0.7 * amp; break;
      case "blink":
        f.gy += Math.sin(t / 1100) * 0.6 * amp; break;
      case "double_blink":
        f.gy += Math.sin(t / 600) * 0.8 * amp; break;
      case "heavy_blink":
        f.gy += 1.8 * amp; break;
      case "slow_blink":
        f.gy += 0.9 * amp; break;
      case "wink":
        f.blinkR = Math.max(f.blinkR, blinkAmount((t + 700) % Math.max(1600, dur), 230)); break;
      case "bounce":
        f.dy += -Math.abs(Math.sin(t / 300)) * 2.4 * amp; break;
      case "float":
        f.dy += Math.sin(t / 520) * 1.9 * amp; break;
      case "nod":
        f.dy += Math.sin(t / 420) * 1.7 * amp; f.rot = Math.sin(t / 420) * 0.03 * amp; break;
      case "shake":
        f.dx += Math.sin(t / 70) * 1.5 * amp; f.rot = Math.sin(t / 90) * 0.04 * amp; break;
      case "tremble":
        f.dx += Math.sin(t / 55) * 1.2 * amp; f.dy += Math.cos(t / 70) * 0.9 * amp; break;
      case "twitch": {
        var tp = (t + (seed % 1400)) % 1500;
        f.dx += tp < 140 ? Math.sin(tp / 140 * Math.PI * 3) * 3.2 * amp : 0;
        break;
      }
      case "laugh":
        f.dx += Math.sin(t / 95) * 1.6 * amp; f.dy += Math.abs(Math.sin(t / 200)) * 1.2 * amp;
        f.mouth = 3.5 + Math.sin(t / 150) * 2 * amp; break;
      case "lean":
        f.rot = 0.05 * Math.sin(t / 800) * amp; f.gx = 2 * amp + Math.sin(t / 1000) * 1.2; break;
      case "tilt":
        f.rot = 0.1 * Math.sin(t / 650) * amp; break;
      case "pop": {
        var pp = (t + (seed % 900)) % 1500, pq = pp < 320 ? Math.sin(pp / 320 * Math.PI) : 0;
        f.scale = 1 + pq * 0.22 * amp; f.dy -= pq * 1.5 * amp;
        break;
      }
      case "heart_pulse":
        f.scale = 1 + Math.sin(t / 430) * 0.08 * amp; break;
      case "sparkle":
        f.scale = 1 + Math.sin(t / 300) * 0.06 * amp; f.gy = -1 + Math.sin(t / 350) * 1.2 * amp; break;
      case "twinkle":
        f.scale = 1 + (Math.floor(t / 260) % 2 ? 0.05 : -0.03) * amp;
        f.gx += (Math.floor(t / 260) % 2 ? 1.5 : -1.5) * amp; break;
      case "spin":
        f.spin = t / 650; f.dx += Math.sin(t / 400) * 1.4 * amp; break;
      case "scan":
        f.gx = Math.sin(t / 800) * 6.5 * amp; break;
      case "focus":
        f.gy = -1.2 + Math.sin(t / 1300) * 0.5; f.gx = Math.sin(t / 1600) * 1.2; break;
      case "think":
        f.gx = 5 * amp + Math.sin(t / 950) * 1.6; f.gy = -2 + Math.sin(t / 1150) * 1.2; break;
      case "listen":
        f.gy = -1.8 + Math.sin(t / 700) * 0.8 * amp; f.rot = 0.04 * Math.sin(t / 900) * amp; break;
      case "look_left":
        f.gx = -6.5 * amp + Math.sin(t / 850) * 1.2; break;
      case "look_right":
        f.gx = 6.5 * amp + Math.sin(t / 850) * 1.2; break;
      case "look_down":
        f.gy = 4.5 * amp + Math.sin(t / 950) * 0.9; break;
      case "look_around":
        f.gx = Math.sin(t / 750) * 6.5 * amp; f.gy = Math.cos(t / 950) * 3 * amp; break;
      case "side_eye":
        f.gx = 5.5 * amp + Math.sin(t / 900) * 1.2; f.gy = Math.sin(t / 1100) * 1.4; break;
      case "peek":
        f.gx = 3 * amp + Math.sin(t / 620) * 4 * amp; f.gy = -1 + Math.sin(t / 620) * 1.2; break;
      case "talk":
        f.mouth = 3 + (Math.sin(t / 120) * 0.5 + 0.5) * 5 * amp; break;
      case "sigh": {
        var sp = (t + (seed % 1700)) % 2500;
        if (sp < 800) { var sq = Math.sin(sp / 800 * Math.PI); f.mouth = 4.5 * sq; f.dy += sq * 1.4 * amp; }
        break;
      }
      case "exhale": {
        var ep = (t + (seed % 1300)) % 2200;
        if (ep < 700) { var eq = Math.sin(ep / 700 * Math.PI); f.mouth = 2.2 * eq; f.dy += eq * 1.1 * amp; }
        break;
      }
      case "droop":
        f.gy += 2.5 * amp + Math.sin(t / 1200) * 1.3; f.dy += Math.sin(t / 1500) * 1.1 * amp; break;
      case "yawn": {
        var yp = (t + (seed % 900)) % 2800;
        if (yp < 1500) { var yq = Math.sin(yp / 1500 * Math.PI); f.mouth = 7.5 * yq; f.gy += 2.5 * yq; f.blink = Math.max(f.blink, yq * 0.7); }
        break;
      }
      case "glitch": {
        var g = Math.floor(t / 95), off = g % 5 === 0 ? 4 : (g % 3 === 0 ? 2 : 1);
        f.glitchL = (g % 2 ? off : -off) * amp; f.glitchR = (g % 2 ? -off : off) * amp;
        f.dy += (g % 7 === 0 ? 2 : 0) * amp;
        break;
      }
      case "low_battery":
        f.battery = 1 - ((t / 7000) % 1) * 0.9; f.gy += 2 * amp; break;
      case "tears":
        f.tear = ((t + (seed % 800)) % 1700) / 1700; break;
      case "blush":
        f.blush = 0.5 + 0.5 * Math.sin(t / 650); f.gy += 1; break;
      case "wave":
        f.rot = Math.sin(t / 380) * 0.07 * amp; f.dy += Math.sin(t / 500) * 1.2 * amp; break;
      default:
        break;
    }

    // "Testar piscada" dá uma piscada extra só na carinha selecionada
    if (blinkKick > Number.NEGATIVE_INFINITY && face === selected) {
      var kickMs = t - blinkKick;
      if (kickMs > 600) blinkKick = Number.NEGATIVE_INFINITY;
      else {
        var kb = blinkAmount(kickMs, 520);
        f.blink = Math.max(f.blink, kb);
        f.blinkR = Math.max(f.blinkR, kb);
      }
    }
    return f;
  }

  function drawFace(canvas, face, overrides, frameOrBlink) {
    if (!canvas || !face) return;
    var ctx = canvas.getContext("2d");
    if (!ctx) return;
    var frame = normalizeFrame(frameOrBlink);
    ctx.imageSmoothingEnabled = false;
    ctx.clearRect(0, 0, 128, 64);
    ctx.fillStyle = "#07100b"; ctx.fillRect(0, 0, 128, 64);
    var scale = (overrides && Number.isFinite(overrides.eyeScale) ? overrides.eyeScale : 1) * frame.scale;
    var gx = (overrides && Number.isFinite(overrides.gazeX) ? overrides.gazeX : (face.gazeX || 0)) + frame.gx;
    var gy = (overrides && Number.isFinite(overrides.gazeY) ? overrides.gazeY : (face.gazeY || 0)) + frame.gy;
    var mouth = (overrides && Number.isFinite(overrides.mouthOpen) ? overrides.mouthOpen : 0) + frame.mouth;
    var w = 23 * scale, h = 25 * scale, eyes = face.eyes || "round";
    ctx.save();
    if (frame.rot) { ctx.translate(64, 34); ctx.rotate(frame.rot); ctx.translate(-64, -34); }
    ctx.translate(frame.dx, frame.dy);
    drawBrow(ctx, 38, 11, w, face.brows || "flat", 0);
    drawBrow(ctx, 90, 11, w, face.brows || "flat", 1);
    eyeShape(ctx, 38 + frame.glitchL, 29, w, h, eyes, 0, gx, gy, frame.blink, frame.spin);
    eyeShape(ctx, 90 + frame.glitchR, 29, w, h, eyes, 1, gx, gy, frame.blinkR, frame.spin);
    drawMouth(ctx, face.mouth || "small", Math.min(10, mouth));
    if (frame.tear >= 0) {
      var ty = 34 + frame.tear * 15;
      ellipse(ctx, 37, ty, 1.6, 2.6, "#f5fff4");
      ellipse(ctx, 89, ty + 4, 1.6, 2.6, "#f5fff4");
    }
    if (face.id === "blushing" || face.id === "hug") {
      var blushWidth = 5 + Math.round(frame.blush * 3);
      ctx.fillStyle = "#f5fff4";
      ctx.fillRect(22, 39, blushWidth, 1);
      ctx.fillRect(106 - blushWidth, 39, blushWidth, 1);
    }
    if (face.id === "low_battery") {
      ctx.strokeStyle = "#f5fff4"; ctx.lineWidth = 1;
      ctx.strokeRect(104, 3, 17, 8);
      ctx.fillRect(121, 6, 2, 3);
      var charge = Math.max(0, Math.round(13 * frame.battery));
      if (charge) ctx.fillRect(106, 5, charge, 4);
    }
    if (face.id === "loading" || face.id === "buffering") {
      ctx.fillStyle = "#f5fff4";
      for (var i = 0; i < 3; i++) {
        var lift = Math.round(Math.abs(Math.sin(frame.load * Math.PI * 2 + i * 1.9)) * 2);
        ctx.fillRect(56 + i * 7, 59 - lift, 3, 2);
      }
    }
    ctx.restore();
  }

  function isFavorite(id) { return favorites.has(id); }

  function visibleFaces() {
    var query = $("search").value.trim().toLocaleLowerCase("pt-BR");
    return faces.filter(function (face) {
      var matchesCategory = category === "all" || (category === "favorites" ? isFavorite(face.id) : face.category === category);
      var searchableText = (face.name + " " + face.id + " " + face.categoryLabel).toLocaleLowerCase("pt-BR");
      return matchesCategory && (!query || searchableText.indexOf(query) >= 0);
    });
  }

  function renderTabs() {
    var nav = $("category-tabs");
    nav.textContent = "";
    categories.forEach(function (item) {
      var button = document.createElement("button");
      button.type = "button";
      button.className = "category-tab" + (category === item[0] ? " active" : "");
      button.textContent = item[1];
      button.setAttribute("aria-pressed", category === item[0] ? "true" : "false");
      button.addEventListener("click", function () { category = item[0]; renderTabs(); renderGrid(); });
      nav.appendChild(button);
    });
  }

  function renderGrid() {
    var grid = $("face-grid");
    var list = visibleFaces();
    grid.textContent = "";
    cardRenderers = [];
    $("face-count").textContent = String(faces.length);
    $("results-count").textContent = list.length + (list.length === 1 ? " expressão exibida" : " expressões exibidas") + " · " + faces.length + " no total";
    if (!list.length) {
      var empty = document.createElement("div");
      empty.className = "empty-state";
      empty.textContent = category === "favorites" ? "Você ainda não favoritou expressões." : category === "custom" ? "Você ainda não salvou carinhas personalizadas." : "Nenhuma carinha encontrada.";
      grid.appendChild(empty);
      return;
    }
    list.forEach(function (face) {
      var card = document.createElement("button");
      card.type = "button";
      card.className = "face-card" + (face.id === selected.id ? " selected" : "");
      card.setAttribute("aria-label", face.name + "; categoria " + (face.categoryLabel || "Personalizada"));
      card.setAttribute("aria-pressed", face.id === selected.id ? "true" : "false");
      var canvas = document.createElement("canvas");
      canvas.width = 128; canvas.height = 64; canvas.setAttribute("aria-hidden", "true");
      drawFace(canvas, face, faceOverrides(face), frameFor(face, nowMs() - motionStart));
      cardRenderers.push({ canvas: canvas, face: face });
      var name = document.createElement("div"); name.className = "face-card-name";
      var title = document.createElement("span"); title.textContent = face.name; name.appendChild(title);
      if (isFavorite(face.id)) { var star = document.createElement("span"); star.className = "star"; star.textContent = "★"; star.setAttribute("aria-label", "Favorita"); name.appendChild(star); }
      var categoryLabel = document.createElement("div"); categoryLabel.className = "face-card-cat";
      categoryLabel.textContent = (face.categoryLabel || "Personalizada") + " · " + face.id;
      card.appendChild(canvas); card.appendChild(name); card.appendChild(categoryLabel);
      card.addEventListener("click", function () { selectFace(face.id); });
      grid.appendChild(card);
    });
  }

  function updateSendState(preserveFeedback) {
    var allowed = connected && !sendingFace && selected && !selected.custom && !selected.unsupported;
    if (allowed && deviceStatus && Array.isArray(deviceStatus.face_ids) && deviceStatus.face_ids.indexOf(selected.id) < 0) allowed = false;
    $("send-face").disabled = !allowed;
    if (preserveFeedback) return;
    if (!connected) {
      $("send-feedback").textContent = "Prévia local. Conecte um Spike compatível para enviar comandos.";
      $("send-feedback").className = "feedback";
    } else if (selected.custom) {
      $("send-feedback").textContent = "Esta cópia está salva só neste navegador; exporte e instale antes de enviar.";
      $("send-feedback").className = "feedback";
    } else if (!allowed) {
      $("send-feedback").textContent = "Esta expressão não consta como instalada no dispositivo.";
      $("send-feedback").className = "feedback";
    } else {
      $("send-feedback").textContent = "Spike conectado. O comando será confirmado pela resposta do dispositivo.";
      $("send-feedback").className = "feedback";
    }
  }

  function renderDetail() {
    if (!selected) return;
    var values = editorValues();
    $("detail-name").textContent = selected.name;
    $("detail-meta").textContent = (selected.categoryLabel || "Personalizada") + " · ID " + selected.id + " · animação " + (selected.animation || "idle");
    $("preview-name").textContent = selected.name;
    $("favorite-toggle").textContent = isFavorite(selected.id) ? "★" : "☆";
    $("favorite-toggle").classList.toggle("favorited", isFavorite(selected.id));
    $("favorite-toggle").setAttribute("aria-label", isFavorite(selected.id) ? "Remover dos favoritos" : "Favoritar expressão");
    var detailFrame = frameFor(selected, nowMs() - motionStart);
    canvases.forEach(function (canvas) { drawFace(canvas, selected, values, detailFrame); });
    $("eye-size-value").textContent = Math.round(values.eyeScale * 100) + "%";
    $("gaze-x-value").textContent = String(values.gazeX);
    $("gaze-y-value").textContent = String(values.gazeY);
    $("mouth-value").textContent = values.mouthOpen ? String(values.mouthOpen) : "base";
    $("delete-custom").hidden = !selected.custom;
    updateSendState(false);
  }

  function selectFace(id) {
    var found = faces.find(function (face) { return face.id === id; });
    if (!found) return;
    selected = found;
    loadEditor(selected);
    renderGrid();
    renderDetail();
  }

  function setConnection(ok, status, message) {
    connected = ok;
    deviceStatus = status || null;
    $("connection-dot").classList.toggle("online", ok);
    $("connection-label").textContent = ok ? "Spike conectado · " + (status.model || status.firmware || "API v1") : "Prévia local · robô desconectado";
    $("connection-result").textContent = message;
    $("connection-result").classList.toggle("connection-success", ok);
    $("connection-result").classList.toggle("connection-error", !ok);
    updateSendState(false);
  }

  function normalizeBaseUrl(raw) {
    var parsed = new URL(raw);
    if (parsed.protocol !== "http:" && parsed.protocol !== "https:") throw new Error("Use um endereço HTTP ou HTTPS.");
    if (!parsed.hostname) throw new Error("Informe o endereço local do Spike.");
    return parsed.origin;
  }

  async function requestJson(url, options, timeoutMs) {
    var controller = new AbortController();
    var timer = window.setTimeout(function () { controller.abort(); }, timeoutMs || 3500);
    try {
      var response = await fetch(url, Object.assign({}, options || {}, { cache: "no-store", signal: controller.signal }));
      var raw = await response.text();
      var data;
      try { data = raw ? JSON.parse(raw) : {}; }
      catch (error) { throw new Error("A API respondeu com JSON inválido."); }
      return { response: response, data: data };
    } catch (error) {
      if (error.name === "AbortError") throw new Error("Tempo esgotado. Confira se o Spike está ligado e na mesma rede.");
      if (error instanceof TypeError) throw new Error("Sem resposta. Confira endereço, Wi-Fi e CORS; file:// pode ser bloqueado pelo navegador.");
      throw error;
    } finally {
      window.clearTimeout(timer);
    }
  }

  async function testConnection() {
    var button = $("test-connection");
    var base;
    try { base = normalizeBaseUrl($("device-url").value.trim().replace(/\/+$/, "")); }
    catch (error) { setConnection(false, null, error.message); return; }

    deviceBaseUrl = base;
    if (!writeStore(storageKeys.deviceUrl, base)) showToast("Não foi possível salvar o endereço neste navegador.");
    button.disabled = true;
    var originalText = button.textContent;
    button.textContent = "Verificando…";
    setConnection(false, null, "Consultando o dispositivo…");
    try {
      var result = await requestJson(base + "/api/v1/status", { method: "GET", headers: { "Accept": "application/json" } }, 3000);
      var data = result.data;
      if (!result.response.ok) throw new Error("HTTP " + result.response.status + ". " + (data.message || "Falha ao consultar o dispositivo."));
      if (String(data.device || "").toLowerCase() !== "spike" || Number(data.api_version) !== 1 || !Array.isArray(data.face_ids)) {
        throw new Error("A resposta não corresponde ao contrato esperado da API Spike v1.");
      }
      setConnection(true, data, "Spike confirmado. API v1 · " + data.face_ids.length + " expressões instaladas.");
      $("connection-panel").hidden = true;
      showToast("Spike conectado");
    } catch (error) {
      setConnection(false, null, error.message || "Não foi possível conectar ao Spike.");
    } finally {
      button.disabled = false;
      button.textContent = originalText;
    }
  }

  async function sendFace() {
    if (!connected || !selected || selected.custom || sendingFace) return;
    var targetId = selected.id;
    var base = deviceBaseUrl;
    var token = ++requestToken;
    sendingFace = true;
    $("send-face").disabled = true;
    $("send-feedback").textContent = "Enviando “" + selected.name + "”…";
    $("send-feedback").className = "feedback";
    try {
      var result = await requestJson(base + "/api/v1/commands", {
        method: "POST",
        headers: { "Content-Type": "application/json", "Accept": "application/json" },
        body: JSON.stringify({ action: "face.set", id: targetId })
      }, 3500);
      var data = result.data;
      if (!result.response.ok || data.ok !== true || (data.state && data.state.face_id !== targetId)) {
        throw new Error(data.message || "O dispositivo não confirmou a expressão.");
      }
      if (token === requestToken) {
        if (selected && selected.id === targetId) {
          $("send-feedback").textContent = "Expressão “" + (catalog.find(function (face) { return face.id === targetId; }) || { name: targetId }).name + "” confirmada pelo Spike.";
          $("send-feedback").className = "feedback success";
        } else {
          showToast("Spike recebeu a expressão selecionada anteriormente.");
        }
      }
    } catch (error) {
      if (token === requestToken) {
        $("send-feedback").textContent = "Não confirmado: " + (error.message || "falha na comunicação.");
        $("send-feedback").className = "feedback error";
      }
      if (error.message && (error.message.indexOf("Sem resposta") === 0 || error.message.indexOf("Tempo esgotado") === 0)) {
        setConnection(false, null, error.message);
        $("send-feedback").textContent = "Não confirmado: " + error.message;
        $("send-feedback").className = "feedback error";
      }
    } finally {
      sendingFace = false;
      updateSendState(true);
    }
  }

  function saveCustom() {
    if (!selected) return;
    var proposed;
    try { proposed = window.prompt("Nome para esta cópia:", selected.name + " personalizada"); }
    catch (error) { showToast("Este navegador não permitiu nomear a cópia."); return; }
    if (!proposed || !proposed.trim()) return;
    var values = editorValues();
    var copy = normalizeStoredFace(Object.assign({}, selected, values, {
      id: makeCustomId(), name: proposed.trim(), category: "custom", categoryLabel: "Personalizadas", custom: true
    }));
    if (!copy) { showToast("Não foi possível criar a cópia desta expressão."); return; }
    customFaces.push(copy);
    if (!writeStore(storageKeys.custom, customFaces)) {
      customFaces.pop();
      showToast("Armazenamento indisponível ou cheio. A cópia não foi salva.");
      return;
    }
    faces = catalog.concat(customFaces);
    category = "custom";
    renderTabs();
    selectFace(copy.id);
    showToast("Carinha salva neste navegador");
  }

  function deleteCustom() {
    if (!selected || !selected.custom) return;
    var confirmed = false;
    try { confirmed = window.confirm("Apagar a carinha “" + selected.name + "” deste navegador?"); }
    catch (error) { showToast("Este navegador não permitiu confirmar a exclusão."); return; }
    if (!confirmed) return;
    var oldFaces = customFaces.slice();
    var deletedId = selected.id;
    customFaces = customFaces.filter(function (face) { return face.id !== deletedId; });
    if (!writeStore(storageKeys.custom, customFaces)) {
      customFaces = oldFaces;
      showToast("Não foi possível salvar a alteração.");
      return;
    }
    favorites.delete(deletedId);
    writeStore(storageKeys.favorites, Array.from(favorites));
    faces = catalog.concat(customFaces);
    selected = catalog.find(function (face) { return face.id === "happy"; }) || catalog[0] || null;
    loadEditor(selected);
    renderTabs(); renderGrid(); renderDetail();
    showToast("Carinha apagada");
  }

  function exportCustom() {
    if (!customFaces.length) { showToast("Ainda não há carinhas personalizadas para exportar."); return; }
    var payload = {
      schema: "spike-custom-faces-v1",
      exportedAt: new Date().toISOString(),
      faces: customFaces.map(function (face) { return Object.assign({}, face); })
    };
    var blob = new Blob([JSON.stringify(payload, null, 2)], { type: "application/json" });
    var url = URL.createObjectURL(blob);
    var link = document.createElement("a");
    link.href = url;
    link.download = "spike-caras-personalizadas-" + new Date().toISOString().slice(0, 10) + ".json";
    document.body.appendChild(link); link.click(); link.remove();
    window.setTimeout(function () { URL.revokeObjectURL(url); }, 1000);
    showToast("Arquivo de carinhas exportado");
  }

  async function importCustomFile(file) {
    if (!file) return;
    if (file.size > 1024 * 1024) { showToast("O arquivo excede o limite de 1 MB."); return; }
    try {
      var data = JSON.parse(await file.text());
      var incoming = Array.isArray(data) ? data : data && data.schema === "spike-custom-faces-v1" && Array.isArray(data.faces) ? data.faces : null;
      if (!incoming) throw new Error("Formato não reconhecido. Escolha um JSON exportado pelo painel do Spike.");
      if (incoming.length > 200 || customFaces.length + incoming.length > 200) throw new Error("O limite é de 200 carinhas personalizadas.");
      var imported = [];
      incoming.forEach(function (raw) {
        var newFace = normalizeStoredFace(Object.assign({}, raw, { id: makeCustomId(), custom: true }));
        if (newFace) imported.push(newFace);
      });
      if (!imported.length) throw new Error("Nenhuma carinha válida foi encontrada no arquivo.");
      var previous = customFaces;
      customFaces = customFaces.concat(imported);
      if (!writeStore(storageKeys.custom, customFaces)) {
        customFaces = previous;
        throw new Error("Não foi possível salvar. O armazenamento pode estar cheio.");
      }
      faces = catalog.concat(customFaces);
      category = "custom";
      renderTabs(); renderGrid();
      selectFace(imported[0].id);
      showToast(imported.length + (imported.length === 1 ? " carinha importada" : " carinhas importadas"));
    } catch (error) {
      showToast(error.message || "Não foi possível importar o arquivo.");
    } finally {
      $("import-file").value = "";
    }
  }

  function blink() {
    blinkKick = nowMs() - motionStart;
  }

  // Loop único de movimento: as duas prévias animam em ritmo cheio e a
  // grade inteira anima em ritmo mais leve, cada carinha com a sua animação.
  function motionLoop(now) {
    var t = now - motionStart;
    var values = editorValues();
    var frame = frameFor(selected, t);
    canvases.forEach(function (canvas) { drawFace(canvas, selected, values, frame); });
    if (now - lastGridFrame >= GRID_FRAME_MS) {
      lastGridFrame = now;
      for (var i = 0; i < cardRenderers.length; i++) {
        var item = cardRenderers[i];
        drawFace(item.canvas, item.face, faceOverrides(item.face), frameFor(item.face, t));
      }
    }
    motionFrame = window.requestAnimationFrame(motionLoop);
  }

  function resetEditor() {
    loadEditor(selected && selected.custom ? Object.assign({}, selected, { eyeScale: 1, gazeX: 0, gazeY: 0, mouthOpen: 0 }) : null);
    renderDetail();
  }

  function openConnectionPanel() {
    $("connection-panel").hidden = false;
    $("device-url").focus();
  }

  function closeConnectionPanel() {
    $("connection-panel").hidden = true;
    $("connection-open").focus();
  }

  $("search").addEventListener("input", renderGrid);
  $("random-face").addEventListener("click", function () {
    var choices = faces.filter(function (face) { return face.id !== (selected && selected.id); });
    if (!choices.length) { showToast("Adicione mais uma carinha para sortear."); return; }
    selectFace(choices[Math.floor(Math.random() * choices.length)].id);
  });
  $("favorite-toggle").addEventListener("click", function () {
    if (!selected) return;
    if (favorites.has(selected.id)) favorites.delete(selected.id); else favorites.add(selected.id);
    if (!writeStore(storageKeys.favorites, Array.from(favorites))) showToast("Não foi possível salvar os favoritos neste navegador.");
    renderGrid(); renderDetail();
  });
  $("send-face").addEventListener("click", sendFace);
  $("reset-editor").addEventListener("click", resetEditor);
  $("save-custom").addEventListener("click", saveCustom);
  $("delete-custom").addEventListener("click", deleteCustom);
  $("export-custom").addEventListener("click", exportCustom);
  $("import-custom").addEventListener("click", function () { $("import-file").click(); });
  $("import-file").addEventListener("change", function (event) { importCustomFile(event.target.files && event.target.files[0]); });
  $("blink-test").addEventListener("click", blink);
  Object.keys(controls).forEach(function (key) { controls[key].addEventListener("input", renderDetail); });
  document.querySelectorAll("[data-face]").forEach(function (button) {
    button.addEventListener("click", function () {
      selectFace(button.getAttribute("data-face"));
      showToast("Prévia atualizada");
    });
  });
  $("connection-open").addEventListener("click", openConnectionPanel);
  $("connection-close").addEventListener("click", closeConnectionPanel);
  $("connection-panel").addEventListener("click", function (event) {
    if (event.target === $("connection-panel")) closeConnectionPanel();
  });
  $("test-connection").addEventListener("click", testConnection);
  $("device-url").value = deviceBaseUrl;
  $("device-url").addEventListener("input", function () { setConnection(false, null, "Endereço alterado. Teste novamente."); });
  document.addEventListener("keydown", function (event) {
    var target = event.target;
    var isEditable = target && (target.isContentEditable || /^(INPUT|TEXTAREA|SELECT)$/.test(target.tagName));
    if (event.key === "/" && !isEditable && !event.ctrlKey && !event.metaKey && !event.altKey) {
      event.preventDefault(); $("search").focus();
    }
    if (event.key === "Escape" && !$("connection-panel").hidden) closeConnectionPanel();
  });

  if (!catalog.length) {
    $("face-grid").textContent = "Não foi possível carregar o catálogo. Confira se data/faces.js está presente.";
  }
  loadEditor(selected);
  renderTabs();
  renderGrid();
  renderDetail();
  motionFrame = window.requestAnimationFrame(motionLoop);
})();
