/*
 * m5stackChanJarvis — 320x240 Web Avatar Simulator
 * Mirrors firmware/main/jarvis/avatar_renderer.cpp & theme_engine.cpp
 */
(function () {
  const THEMES = [
    { name: "JARVIS Blue", primary: [0, 212, 255], secondary: [0, 74, 173], accent: [120, 240, 255], core: [235, 250, 255] },
    { name: "Arc Reactor", primary: [80, 235, 255], secondary: [15, 110, 210], accent: [210, 250, 255], core: [255, 255, 255] },
    { name: "Cyberpunk", primary: [255, 0, 170], secondary: [0, 225, 255], accent: [255, 230, 0], core: [255, 220, 255] },
    { name: "Matrix Green", primary: [0, 255, 102], secondary: [0, 100, 40], accent: [140, 255, 180], core: [225, 255, 235] },
    { name: "Ultron Red", primary: [255, 36, 48], secondary: [130, 10, 20], accent: [255, 140, 60], core: [255, 225, 220] },
    { name: "Purple AI", primary: [185, 80, 255], secondary: [75, 20, 165], accent: [230, 160, 255], core: [245, 230, 255] },
    { name: "Golden AI", primary: [255, 196, 36], secondary: [150, 90, 10], accent: [255, 235, 140], core: [255, 250, 220] },
    { name: "White Hologram", primary: [230, 240, 255], secondary: [100, 125, 160], accent: [255, 255, 255], core: [255, 255, 255] },
    { name: "AMOLED Black", primary: [0, 160, 220], secondary: [0, 45, 80], accent: [80, 200, 255], core: [180, 235, 255] },
    { name: "Rainbow Dynamic", rainbow: true }
  ];

  function hsv(h, s, v) {
    const f = (n, k = (n + h / 60) % 6) => v - v * s * Math.max(Math.min(k, 4 - k, 1), 0);
    return [Math.round(f(5) * 255), Math.round(f(3) * 255), Math.round(f(1) * 255)];
  }
  const rgba = (c, a = 1) => `rgba(${c[0]},${c[1]},${c[2]},${a})`;

  function resolvePalette(themeIdx, state, t) {
    let base = THEMES[themeIdx] || THEMES[0];
    if (base.rainbow) {
      const h = (t * 45) % 360;
      base = { primary: hsv(h, 0.92, 1), secondary: hsv(h + 60, 0.85, 0.55), accent: hsv(h + 140, 0.75, 1), core: [245, 250, 255] };
    }
    const overrides = {
      BOOTING: { primary: [40, 190, 255], secondary: [10, 60, 150], accent: [220, 245, 255], core: [255, 255, 255] },
      LISTENING: { primary: [0, 255, 240], secondary: [0, 110, 145], accent: [175, 255, 255], core: [240, 255, 255] },
      THINKING: { primary: [175, 70, 255], secondary: [75, 20, 160], accent: [230, 165, 255], core: [250, 235, 255] },
      SPEAKING: { primary: [60, 230, 255], secondary: base.secondary, accent: [210, 250, 255], core: [255, 255, 255] },
      SUCCESS: { primary: [0, 240, 120], secondary: [0, 110, 55], accent: [160, 255, 200], core: [235, 255, 240] },
      ERROR: { primary: [255, 40, 50], secondary: [130, 12, 18], accent: [255, 145, 110], core: [255, 225, 220] },
      OFFLINE: { primary: [255, 175, 25], secondary: [120, 70, 10], accent: [255, 220, 120], core: [255, 245, 210] },
      SLEEPING: { primary: [15, 70, 145], secondary: [5, 22, 60], accent: [40, 105, 180], core: [90, 150, 220] },
      UPDATING: { primary: [200, 235, 255], secondary: [0, 120, 230], accent: [255, 255, 255], core: [255, 255, 255] },
      LOW_BATTERY: { primary: [255, 115, 20], secondary: [120, 42, 5], accent: [255, 185, 95], core: [255, 235, 200] },
      CHARGING: { primary: [40, 245, 130], secondary: [10, 115, 55], accent: [170, 255, 205], core: [235, 255, 245] },
      MUSIC: { primary: hsv((t * 90) % 360, 0.95, 1), secondary: hsv((t * 90 + 80) % 360, 0.85, 0.55), accent: hsv((t * 90 + 170) % 360, 0.8, 1), core: [250, 250, 255] }
    };
    return overrides[state] || base;
  }

  function createJarvisRenderer(canvas, opts = {}) {
    const ctx = canvas.getContext("2d");
    const W = 320, H = 240, cx = 160, cy = 120;
    const particles = Array.from({ length: 96 }, (_, i) => ({
      a: (i * 2.39996) % (Math.PI * 2),
      r: 28 + ((i * 37) % 78),
      sp: (i % 2 === 0 ? 1 : -1) * (0.35 + ((i * 19) % 100) / 90),
      tilt: 0.3 + ((i * 13) % 65) / 100,
      ph: i * 0.7,
      sz: i % 3 === 0 ? 2 : 1.2
    }));
    const nodes = Array.from({ length: 24 }, (_, i) => ({
      x: 40 + ((i * 73) % 240), y: 30 + ((i * 53) % 180),
      vx: ((i % 2 ? 1 : -1) * (10 + (i % 15))), vy: ((i % 3 ? -1 : 1) * (8 + (i % 12))), ph: i * 0.5
    }));

    const cfg = {
      avatar: opts.avatar ?? 1,
      theme: opts.theme ?? 0,
      state: opts.state ?? "IDLE",
      audio: 0,
      autoVoice: opts.autoVoice ?? false,
      speed: 1.0,
      particles: 56,
      bootStart: performance.now()
    };

    function drawGlow(x, y, r, pal, gain = 1) {
      const g = ctx.createRadialGradient(x, y, 1, x, y, Math.max(4, r));
      g.addColorStop(0, rgba(pal.core, Math.min(1, 0.95 * gain)));
      g.addColorStop(0.45, rgba(pal.primary, Math.min(1, 0.65 * gain)));
      g.addColorStop(1, "rgba(0,0,0,0)");
      ctx.fillStyle = g;
      ctx.beginPath(); ctx.arc(x, y, r, 0, Math.PI * 2); ctx.fill();
    }

    function drawHud(pal, state, t) {
      ctx.strokeStyle = rgba(pal.primary, 0.45);
      ctx.lineWidth = 1.2;
      const m = 10, L = 14;
      [[m, m, m + L, m, m, m + L], [W - m, m, W - m - L, m, W - m, m + L],
       [m, H - m, m + L, H - m, m, H - m - L], [W - m, H - m, W - m - L, H - m, W - m, H - m - L]].forEach(p => {
        ctx.beginPath(); ctx.moveTo(p[2], p[3]); ctx.lineTo(p[0], p[1]); ctx.lineTo(p[4], p[5]); ctx.stroke();
      });
      ctx.fillStyle = rgba(pal.accent, 0.85);
      ctx.font = "bold 10px monospace";
      ctx.textAlign = "center";
      ctx.fillText(`J.A.R.V.I.S // ${state}`, cx, 18);
      if (state === "UPDATING") {
        const p = (t * 0.25) % 1;
        ctx.strokeStyle = rgba(pal.primary, 0.6);
        ctx.strokeRect(90, H - 22, 140, 6);
        ctx.fillStyle = rgba(pal.accent, 0.9);
        ctx.fillRect(91, H - 21, 138 * p, 4);
      }
    }

    function frame(now) {
      const t = now / 1000;
      const pal = resolvePalette(cfg.theme, cfg.state, t);
      const audio = cfg.autoVoice ? (0.35 + 0.28 * Math.sin(t * 10) + 0.18 * Math.sin(t * 21)) : cfg.audio;
      let sp = cfg.speed;
      if (cfg.state === "THINKING") sp *= 2.4;
      else if (cfg.state === "SPEAKING") sp *= 1.5;
      else if (cfg.state === "SLEEPING" || cfg.state === "OFFLINE") sp *= 0.4;

      ctx.fillStyle = "#000000";
      ctx.fillRect(0, 0, W, H);

      const av = Number(cfg.avatar);
      if (av === 0) {
        // Original StackChan
        const blink = (t % 4.2) > 4.02 || cfg.state === "SLEEPING";
        ctx.fillStyle = "#FFFFFF";
        if (blink) {
          ctx.fillRect(88, 94, 34, 4); ctx.fillRect(198, 94, 34, 4);
        } else {
          ctx.beginPath(); ctx.arc(105, 96, 12, 0, Math.PI * 2); ctx.arc(215, 96, 12, 0, Math.PI * 2); ctx.fill();
        }
        const mh = 5 + audio * 26;
        ctx.fillRect(136, 152 - mh / 2, 48, mh);
      } else if (av === 1) {
        // JARVIS Orb
        let sc = cfg.state === "SLEEPING" ? 0.55 : 1.0;
        if (cfg.state === "BOOTING") sc = Math.min(1, Math.max(0.15, (now - cfg.bootStart) / 2600));
        const r = 56 * sc * (1 + 0.05 * Math.sin(t * 2.4 * sp) + audio * 0.3);
        drawGlow(cx, cy, r * 0.9, pal, 0.9 + audio * 0.5);

        ctx.strokeStyle = rgba(pal.primary, 0.5);
        ctx.lineWidth = 1.1;
        for (let i = 0; i < 3; i++) {
          ctx.save();
          ctx.translate(cx, cy);
          ctx.rotate(t * (0.45 + i * 0.22) * sp * (i % 2 ? -1 : 1));
          ctx.beginPath();
          ctx.ellipse(0, 0, r * 0.78, r * (0.28 + i * 0.22), 0, 0, Math.PI * 2);
          ctx.stroke();
          ctx.restore();
        }
        ctx.lineWidth = 2;
        ctx.strokeStyle = rgba(pal.primary, 0.9);
        ctx.beginPath(); ctx.arc(cx, cy, r * 1.08, t * sp, t * sp + 2.2); ctx.stroke();
        ctx.strokeStyle = rgba(pal.accent, 0.9);
        ctx.beginPath(); ctx.arc(cx, cy, r * 1.08, t * sp + Math.PI, t * sp + Math.PI + 1.8); ctx.stroke();
        ctx.lineWidth = 1.2;
        ctx.strokeStyle = rgba(pal.primary, 0.65);
        ctx.beginPath(); ctx.arc(cx, cy, r * 1.24, -t * 0.85 * sp, -t * 0.85 * sp + 1.6); ctx.stroke();

        if (audio > 0.04 || cfg.state === "LISTENING" || cfg.state === "SPEAKING") {
          const wp = (t * (1.4 + audio * 2)) % 1;
          ctx.strokeStyle = rgba(pal.accent, (1 - wp) * (0.4 + audio * 0.6));
          ctx.beginPath(); ctx.arc(cx, cy, r * (0.95 + wp * 0.7), 0, Math.PI * 2); ctx.stroke();
        }

        const nP = Math.min(cfg.particles, cfg.state === "SLEEPING" ? 18 : cfg.particles);
        for (let i = 0; i < nP; i++) {
          const p = particles[i];
          const a = p.a + t * p.sp * sp;
          let rm = p.r * sc * (1 + audio * 0.25 * Math.sin(t * 6 + p.ph));
          if (cfg.state === "CHARGING") rm = 22 + (1 - ((t * 0.6 + p.ph) % 1)) * 76 * sc;
          ctx.fillStyle = rgba(i % 3 === 0 ? pal.accent : pal.primary, 0.85);
          ctx.fillRect(cx + Math.cos(a) * rm, cy + Math.sin(a) * rm * p.tilt, p.sz, p.sz);
        }
      } else if (av === 2) {
        // JARVIS Reactor
        drawGlow(cx, cy, 42 + audio * 14, pal, 1.1);
        ctx.strokeStyle = rgba(pal.primary, 0.85); ctx.lineWidth = 2;
        ctx.beginPath(); ctx.arc(cx, cy, 82, 0, Math.PI * 2); ctx.stroke();
        ctx.beginPath(); ctx.arc(cx, cy, 52, 0, Math.PI * 2); ctx.stroke();
        ctx.lineWidth = 7; ctx.strokeStyle = rgba(pal.accent, 0.9);
        for (let i = 0; i < 10; i++) {
          const a = t * 0.6 * sp + (i / 10) * Math.PI * 2;
          ctx.beginPath(); ctx.arc(cx, cy, 66, a, a + 0.34); ctx.stroke();
        }
      } else if (av === 3) {
        // AI Neural Network
        nodes.forEach(n => {
          n.x += n.vx * 0.016 * sp * (1 + audio); n.y += n.vy * 0.016 * sp * (1 + audio);
          if (n.x < 28 || n.x > W - 28) n.vx *= -1;
          if (n.y < 28 || n.y > H - 28) n.vy *= -1;
        });
        ctx.lineWidth = 1;
        for (let i = 0; i < nodes.length; i++) {
          for (let j = i + 1; j < nodes.length; j++) {
            const d = Math.hypot(nodes[i].x - nodes[j].x, nodes[i].y - nodes[j].y);
            if (d < 70) {
              ctx.strokeStyle = rgba(pal.secondary, (1 - d / 70) * 0.9);
              ctx.beginPath(); ctx.moveTo(nodes[i].x, nodes[i].y); ctx.lineTo(nodes[j].x, nodes[j].y); ctx.stroke();
            }
          }
        }
        nodes.forEach(n => {
          ctx.fillStyle = rgba(pal.primary, 0.95);
          ctx.beginPath(); ctx.arc(n.x, n.y, 3 + audio * 3, 0, Math.PI * 2); ctx.fill();
        });
      } else if (av === 4) {
        // Smiley AI
        drawGlow(106, 96, 24, pal, 0.95); drawGlow(214, 96, 24, pal, 0.95);
        ctx.strokeStyle = rgba(pal.accent, 0.95); ctx.lineWidth = 3;
        ctx.beginPath();
        if (audio > 0.1) ctx.ellipse(cx, 166, 28 + audio * 12, 4 + audio * 22, 0, 0, Math.PI * 2);
        else ctx.arc(cx, 148, 34, 0.35, Math.PI - 0.35);
        ctx.stroke();
      } else if (av === 5) {
        // Cyber Eye
        const lx = Math.sin(t * 0.9) * 14, ly = Math.cos(t * 0.6) * 8;
        ctx.strokeStyle = rgba(pal.secondary, 0.8); ctx.lineWidth = 2;
        ctx.beginPath(); ctx.arc(cx, cy, 84, 0, Math.PI * 2); ctx.stroke();
        ctx.strokeStyle = rgba(pal.primary, 0.95);
        ctx.beginPath(); ctx.arc(cx, cy, 76, t * sp, t * sp + 2.4); ctx.stroke();
        drawGlow(cx + lx, cy + ly, 42 + audio * 10, pal, 1.0);
        ctx.fillStyle = "#000"; ctx.beginPath(); ctx.arc(cx + lx, cy + ly, Math.max(8, 16 - audio * 6), 0, Math.PI * 2); ctx.fill();
      } else if (av === 6) {
        // Audio Spectrum
        const bars = 24, bw = 8, gap = 3, sx = (W - bars * (bw + gap)) / 2;
        for (let i = 0; i < bars; i++) {
          const wave = Math.max(audio * (0.5 + 0.5 * Math.sin(t * 7 + i * 0.7)), 0.12 + 0.08 * Math.sin(t * 3.5 + i * 0.45));
          const h = wave * 84;
          const grad = ctx.createLinearGradient(0, cy - h, 0, cy + h);
          grad.addColorStop(0, rgba(pal.accent, 0.95));
          grad.addColorStop(0.5, rgba(pal.primary, 0.95));
          grad.addColorStop(1, rgba(pal.accent, 0.95));
          ctx.fillStyle = grad;
          ctx.fillRect(sx + i * (bw + gap), cy - h, bw, h * 2);
        }
      } else if (av === 7) {
        // HAL Interface
        ctx.strokeStyle = "#7a8290"; ctx.lineWidth = 4;
        ctx.beginPath(); ctx.arc(cx, cy, 86, 0, Math.PI * 2); ctx.stroke();
        drawGlow(cx, cy, 52 + audio * 18, { core: [255, 220, 130], primary: [220, 18, 18] }, 1.2);
      }

      if (av !== 0) drawHud(pal, cfg.state, t);
      requestAnimationFrame(frame);
    }

    requestAnimationFrame(frame);
    return cfg;
  }

  window.createJarvisRenderer = createJarvisRenderer;

  // Bind controls when running on standalone simulator page
  const canvas = document.getElementById("jarvisCanvas");
  if (canvas && document.getElementById("selAvatar")) {
    const cfg = createJarvisRenderer(canvas);
    const metaState = document.getElementById("metaState");
    document.getElementById("selAvatar").addEventListener("change", e => (cfg.avatar = +e.target.value));
    document.getElementById("selTheme").addEventListener("change", e => (cfg.theme = +e.target.value));
    document.getElementById("selState").addEventListener("change", e => {
      cfg.state = e.target.value;
      metaState.textContent = `STATE: ${cfg.state}`;
      if (cfg.state === "BOOTING") cfg.bootStart = performance.now();
    });
    document.getElementById("rngAudio").addEventListener("input", e => {
      cfg.autoVoice = false;
      cfg.audio = +e.target.value / 100;
      document.getElementById("valAudio").textContent = `${e.target.value}%`;
    });
    document.getElementById("rngSpeed").addEventListener("input", e => {
      cfg.speed = +e.target.value / 100;
      document.getElementById("valSpeed").textContent = `${e.target.value}%`;
    });
    document.getElementById("rngParticles").addEventListener("input", e => {
      cfg.particles = +e.target.value;
      document.getElementById("valParticles").textContent = e.target.value;
    });
    document.getElementById("btnAutoVoice").addEventListener("click", () => {
      cfg.autoVoice = !cfg.autoVoice;
      cfg.state = cfg.autoVoice ? "SPEAKING" : "IDLE";
      document.getElementById("selState").value = cfg.state;
      metaState.textContent = `STATE: ${cfg.state}`;
    });
    document.getElementById("btnBoot").addEventListener("click", () => {
      cfg.state = "BOOTING";
      cfg.bootStart = performance.now();
      document.getElementById("selState").value = "BOOTING";
      metaState.textContent = "STATE: BOOTING";
    });
    document.getElementById("btnFullscreen").addEventListener("click", () => {
      const bezel = document.getElementById("bezel");
      if (bezel.requestFullscreen) bezel.requestFullscreen();
    });
  }
})();
