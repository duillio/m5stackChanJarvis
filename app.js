/*
 * JARVIS Firmware Center — WebFlash & Integrated Web Serial Monitor
 */
(function () {
  // Start animated JARVIS Orb preview in hero
  const heroCanvas = document.getElementById("heroOrb");
  if (heroCanvas && window.createJarvisRenderer) {
    window.createJarvisRenderer(heroCanvas, { avatar: 1, theme: 0, state: "SPEAKING", autoVoice: true });
  }

  // Channel selector + destructive install warning
  const selChannel = document.getElementById("selChannel");
  const espBtn = document.getElementById("espInstallBtn");
  const warnBox = document.getElementById("flashWarning");
  selChannel.addEventListener("change", () => {
    const manifest = selChannel.value;
    espBtn.setAttribute("manifest", manifest);
    if (manifest.includes("erase")) {
      warnBox.innerHTML =
        "<strong>ATENÇÃO — INSTALAÇÃO DESTRUTIVA:</strong> Esta opção apaga toda a flash (incluindo Wi-Fi e configurações salvas em NVS). Faça backup antes!";
      warnBox.style.borderColor = "rgba(255, 66, 82, 0.7)";
      warnBox.style.color = "#ffadb5";
    } else {
      warnBox.innerHTML =
        "<strong>Modo seguro (Preservar NVS):</strong> Grava bootloader, tabela de partições, otadata, firmware e assets preservando a partição NVS (<code>0x9000</code>).";
      warnBox.style.borderColor = "rgba(255, 170, 43, 0.4)";
      warnBox.style.color = "#ffd48a";
    }
  });

  // Web Serial Monitor (115200 baud)
  let port = null;
  let reader = null;
  let writer = null;
  let keepReading = false;
  let paused = false;
  const allLines = [];

  const logEl = document.getElementById("serialLog");
  const badge = document.getElementById("serialBadge");
  const btnConn = document.getElementById("btnSerialConnect");
  const btnDisc = document.getElementById("btnSerialDisconnect");
  const btnPause = document.getElementById("btnSerialPause");
  const selFilter = document.getElementById("selLogFilter");
  const chkAuto = document.getElementById("chkAutoScroll");

  function setBadge(text, cls) {
    badge.textContent = text;
    badge.className = `badge ${cls || ""}`;
  }

  function classify(line) {
    const u = line.toUpperCase();
    if (u.includes("ERR") || u.includes("FAIL") || u.includes("PANIC") || u.startsWith("E (")) return "ERROR";
    if (u.includes("WIFI") || u.includes("IP:") || u.includes("RSSI") || u.includes("NETWORK")) return "WIFI";
    if (u.includes("AUDIO") || u.includes("I2S") || u.includes("MIC")) return "AUDIO";
    if (u.includes("AVATAR") || u.includes("JARVIS") || u.includes("FPS")) return "AVATAR";
    if (u.includes("AI") || u.includes("XIAOZHI")) return "AI";
    if (u.includes("HTTP") || u.includes("WEB")) return "WEB";
    return "SYSTEM";
  }

  function parseTelemetry(line) {
    let wifiUpdated = false;
    const ipM = line.match(/IP:\s*([0-9]+\.[0-9]+\.[0-9]+\.[0-9]+)/i);
    if (ipM) { document.getElementById("tIp").textContent = ipM[1]; wifiUpdated = true; }
    const rssiM = line.match(/RSSI[:=]\s*(-?\d+)/i);
    if (rssiM) { document.getElementById("tRssi").textContent = `${rssiM[1]} dBm`; wifiUpdated = true; }
    const heapM = line.match(/Heap:\s*(\d+)\s*KB/i);
    if (heapM) document.getElementById("tHeap").textContent = `${heapM[1]} KB`;
    const fpsM = line.match(/FPS:\s*(\d+)/i);
    if (fpsM) document.getElementById("tFps").textContent = fpsM[1];
    const upM = line.match(/Uptime:\s*(\d+s)/i);
    if (upM) document.getElementById("tUptime").textContent = upM[1];
    const ssidM = line.match(/Wi-?Fi:\s*([^\s(,]+)/i);
    if (ssidM) { document.getElementById("tSsid").textContent = ssidM[1]; wifiUpdated = true; }
    const wakeM = line.match(/WAKE[_ ]?WORD[:=]\s*([^\r\n|]+)/i);
    if (wakeM) document.getElementById("tWake").textContent = wakeM[1].trim();
    if (wifiUpdated && typeof window._refreshWifiBoxIfVisible === "function") {
      window._refreshWifiBoxIfVisible();
    }
  }

  function renderLog() {
    const filter = selFilter.value;
    const visible = allLines.filter(item => filter === "ALL" || item.cat === filter).map(item => item.text);
    logEl.textContent = visible.slice(-500).join("\n");
    if (chkAuto.checked) logEl.scrollTop = logEl.scrollHeight;
  }

  function appendLine(text) {
    const cat = classify(text);
    allLines.push({ cat, text });
    if (allLines.length > 2000) allLines.shift();
    parseTelemetry(text);
    if (!paused) renderLog();
  }

  async function disconnectSerial() {
    keepReading = false;
    try { if (reader) { await reader.cancel(); reader.releaseLock(); } } catch (_) {}
    try { if (writer) { writer.releaseLock(); } } catch (_) {}
    try { if (port) { await port.close(); } } catch (_) {}
    reader = null; writer = null; port = null;
    btnConn.disabled = false;
    btnDisc.disabled = true;
    setBadge("DESCONECTADO", "");
    appendLine("[SYSTEM] Porta serial desconectada.");
  }

  async function connectSerial() {
    if (!("serial" in navigator)) {
      setBadge("SEM WEB SERIAL", "err");
      appendLine("[ERROR] Seu navegador não suporta Web Serial API. Utilize Chrome ou Edge.");
      return;
    }
    try {
      port = await navigator.serial.requestPort();
      await port.open({ baudRate: 115200 });
      keepReading = true;
      btnConn.disabled = true;
      btnDisc.disabled = false;
      setBadge("CONECTADO @ 115200", "ok");
      appendLine("[SYSTEM] Conectado à porta serial @ 115200 baud.");

      const decoder = new TextDecoderStream();
      port.readable.pipeTo(decoder.writable).catch(() => {});
      reader = decoder.readable.getReader();
      writer = port.writable.getWriter();

      let buf = "";
      while (keepReading) {
        const { value, done } = await reader.read();
        if (done) break;
        buf += value;
        const parts = buf.split(/\r?\n/);
        buf = parts.pop() || "";
        parts.forEach(l => { if (l.trim()) appendLine(l); });
      }
    } catch (err) {
      setBadge("ERRO SERIAL", "err");
      appendLine(`[ERROR] Falha serial: ${err.message || err}`);
      await disconnectSerial();
    }
  }

  // Release serial port automatically when user clicks Install so ESP Web Tools has exclusive access
  espBtn.addEventListener("click", () => {
    if (port) {
      appendLine("[SYSTEM] Liberando porta serial para o ESP Web Tools...");
      disconnectSerial();
    }
  });

  btnConn.addEventListener("click", connectSerial);
  btnDisc.addEventListener("click", disconnectSerial);
  btnPause.addEventListener("click", () => {
    paused = !paused;
    btnPause.textContent = paused ? "Retomar" : "Pausar";
    if (!paused) renderLog();
  });
  document.getElementById("btnSerialClear").addEventListener("click", () => {
    allLines.length = 0;
    logEl.textContent = "";
  });
  document.getElementById("btnSerialCopy").addEventListener("click", async () => {
    await navigator.clipboard.writeText(logEl.textContent);
    appendLine("[SYSTEM] Logs copiados para a área de transferência.");
  });
  document.getElementById("btnSerialExport").addEventListener("click", () => {
    const blob = new Blob([allLines.map(x => x.text).join("\n")], { type: "text/plain" });
    const a = document.createElement("a");
    a.href = URL.createObjectURL(blob);
    a.download = `jarvis-serial-${Date.now()}.log`;
    a.click();
  });
  selFilter.addEventListener("change", renderLog);

  async function sendRaw(cmd, maskInLog = false) {
    if (!writer) {
      appendLine("[ERROR] Conecte à porta serial antes de enviar comandos.");
      return false;
    }
    try {
      const enc = new TextEncoder();
      await writer.write(enc.encode(cmd + "\r\n"));
      appendLine(maskInLog ? "[WIFI] Credenciais Wi-Fi enviadas com segurança (senha oculta)." : `[TX] ${cmd}`);
      return true;
    } catch (err) {
      appendLine(`[ERROR] Falha ao enviar comando serial: ${err.message || err}`);
      return false;
    }
  }

  document.getElementById("btnSerialSend").addEventListener("click", () => {
    const inp = document.getElementById("inpSerialCmd");
    if (inp.value.trim()) {
      sendRaw(inp.value.trim(), false);
      inp.value = "";
    }
  });

  const selWake = document.getElementById("selWakePhrase");
  const inpWakeCustom = document.getElementById("inpWakeCustom");
  const wakeFeedback = document.getElementById("wakeFeedback");

  function showWakeFeedback(ok, title, steps) {
    if (!wakeFeedback) return;
    wakeFeedback.hidden = false;
    wakeFeedback.className = `feedback-box ${ok ? "ok" : "err"}`;
    const listHtml = steps.map(s => `<li>${s}</li>`).join("");
    wakeFeedback.innerHTML = `<strong>${ok ? "✓ Sucesso:" : "✕ Erro:"}</strong> ${title}<ol>${listHtml}</ol>`;
  }

  if (selWake && inpWakeCustom) {
    selWake.addEventListener("change", () => {
      const isCustom = selWake.value === "CUSTOM";
      inpWakeCustom.disabled = !isCustom;
      if (isCustom) inpWakeCustom.focus();
      else inpWakeCustom.value = "";
      if (wakeFeedback) wakeFeedback.hidden = true;
    });
    document.getElementById("btnWakeSend").addEventListener("click", async () => {
      const phrase = (selWake.value === "CUSTOM" ? inpWakeCustom.value : selWake.value).trim();
      if (!phrase) {
        appendLine("[ERROR] Informe uma frase de ativação válida.");
        showWakeFeedback(false, "Frase de ativação vazia.", [
          "Selecione uma frase predefinida ou digite uma frase personalizada.",
          "Clique novamente em <strong>Aplicar Frase</strong>."
        ]);
        return;
      }
      if (phrase.length > 48) {
        appendLine("[ERROR] A frase de ativação deve ter no máximo 48 caracteres.");
        showWakeFeedback(false, "Frase muito longa (máximo de 48 caracteres).", [
          "Reduza o texto para até 48 caracteres.",
          "Clique novamente em <strong>Aplicar Frase</strong>."
        ]);
        return;
      }
      if (!writer) {
        appendLine("[ERROR] Conecte à porta serial antes de aplicar a frase de ativação.");
        showWakeFeedback(false, "Dispositivo não conectado na porta serial.", [
          "Conecte o M5Stack StackChan ao computador via cabo USB-C de dados.",
          "Clique em <strong>Conectar Serial</strong> no topo esquerdo e selecione a porta do ESP32-S3.",
          "Depois de conectado, clique novamente em <strong>Aplicar Frase</strong>."
        ]);
        return;
      }
      const ok = await sendRaw(`JARVIS:WAKE_SET:${phrase}`, false);
      if (ok) {
        document.getElementById("tWake").textContent = phrase;
        const safePhrase = phrase.replace(/[<>&"]/g, "");
        showWakeFeedback(true, `Frase <code>${safePhrase}</code> enviada ao StackChan!`, [
          "Verifique no <strong>Monitor Serial</strong> acima se o dispositivo confirmou o recebimento.",
          "A configuração é gravada em NVS; se desejar, reinicie o StackChan para validar no boot.",
          "Próximo passo: teste falando a frase de ativação ou toque uma vez na tela do StackChan para iniciar a escuta (o modelo ESP-SR nativo reconhece <code>Hi StackChan</code> localmente)."
        ]);
      } else {
        showWakeFeedback(false, "Falha ao transmitir o comando pela porta serial.", [
          "Verifique se o cabo USB-C continua conectado e se nenhum outro programa está usando a porta.",
          "Clique em <strong>Desconectar</strong>, reconecte a porta serial e tente novamente."
        ]);
      }
    });
  }

  const wifiFeedback = document.getElementById("wifiFeedback");

  function renderWifiStatusBox(headerMsg, isOk = true) {
    if (!wifiFeedback) return;
    const ssid = document.getElementById("tSsid").textContent || "—";
    const ip = document.getElementById("tIp").textContent || "—";
    const rssi = document.getElementById("tRssi").textContent || "—";
    const hasIp = ip && ip !== "—" && ip !== "0.0.0.0";
    const ccLink = hasIp
      ? `<a href="http://${ip}/" target="_blank" rel="noopener" style="color:var(--accent);font-weight:700;">http://${ip}/</a>`
      : "<code>aguardando IP do dispositivo</code>";
    wifiFeedback.hidden = false;
    wifiFeedback.className = `feedback-box ${isOk ? "ok" : "err"}`;
    wifiFeedback.innerHTML =
      `<strong>${isOk ? "✓" : "✕"} ${headerMsg}</strong>` +
      `<div style="margin-top:6px;font-family:monospace;font-size:.8rem;">` +
      `SSID: <strong>${ssid}</strong> &nbsp;|&nbsp; IP: <strong>${ip}</strong> &nbsp;|&nbsp; RSSI: <strong>${rssi}</strong><br>` +
      `Control Center: ${ccLink} &nbsp;|&nbsp; Senha: <em>oculta por segurança</em></div>`;
  }

  window._refreshWifiBoxIfVisible = () => {
    if (wifiFeedback && !wifiFeedback.hidden) {
      renderWifiStatusBox("Configuração Wi-Fi atualizada em tempo real:", true);
    }
  };

  const btnWifiRefresh = document.getElementById("btnWifiRefresh");
  if (btnWifiRefresh) {
    btnWifiRefresh.addEventListener("click", async () => {
      if (!writer) {
        appendLine("[ERROR] Conecte à porta serial para consultar as configurações de Wi-Fi.");
        if (wifiFeedback) {
          wifiFeedback.hidden = false;
          wifiFeedback.className = "feedback-box err";
          wifiFeedback.innerHTML =
            `<strong>✕ Erro: Porta serial desconectada.</strong>` +
            `<ol><li>Conecte o StackChan via USB-C.</li><li>Clique em <strong>Conectar Serial</strong> no topo esquerdo.</li><li>Clique novamente em <strong>Atualizar / Exibir Wi-Fi</strong>.</li></ol>`;
        }
        return;
      }
      await sendRaw("JARVIS:WIFI_STATUS", false);
      renderWifiStatusBox("Consulta Wi-Fi enviada (JARVIS:WIFI_STATUS). Dados atuais:", true);
    });
  }

  document.getElementById("btnWifiSend").addEventListener("click", async () => {
    const ssid = document.getElementById("wifiSsid").value.trim();
    const pass = document.getElementById("wifiPass").value;
    if (!ssid) {
      appendLine("[ERROR] Informe o SSID da rede Wi-Fi.");
      if (wifiFeedback) {
        wifiFeedback.hidden = false;
        wifiFeedback.className = "feedback-box err";
        wifiFeedback.innerHTML = "<strong>✕ Erro:</strong> Informe o SSID da rede Wi-Fi antes de enviar.";
      }
      return;
    }
    if (!writer) {
      appendLine("[ERROR] Conecte à porta serial antes de enviar credenciais Wi-Fi.");
      if (wifiFeedback) {
        wifiFeedback.hidden = false;
        wifiFeedback.className = "feedback-box err";
        wifiFeedback.innerHTML =
          `<strong>✕ Erro: Porta serial desconectada.</strong>` +
          `<ol><li>Clique em <strong>Conectar Serial</strong> no topo esquerdo.</li><li>Depois clique novamente em <strong>Enviar Wi-Fi</strong>.</li></ol>`;
      }
      return;
    }
    const ok = await sendRaw(`JARVIS:WIFI_SET:${ssid}:${pass}`, true);
    document.getElementById("wifiPass").value = "";
    if (ok) {
      document.getElementById("tSsid").textContent = ssid;
      renderWifiStatusBox(`Credenciais enviadas para "${ssid.replace(/[<>&"]/g, "")}". Aguarde alguns segundos e clique em Atualizar / Exibir Wi-Fi para ver o IP:`, true);
    } else {
      renderWifiStatusBox("Falha ao enviar credenciais pela porta serial.", false);
    }
  });
})();
