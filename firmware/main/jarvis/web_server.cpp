/*
 * SPDX-FileCopyrightText: 2026 Duillio / m5stackChanJarvis Contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "web_server.h"
#include "motion_engine.h"

#ifdef ESP_PLATFORM
#include <ArduinoJson.h>
#include <esp_heap_caps.h>
#include <esp_http_server.h>
#include <esp_log.h>
#include <esp_system.h>
#include <hal/hal.h>
#include <wifi_manager.h>
#include <cstring>

namespace jarvis {

static const char* TAG = "JarvisWeb";

static const char kControlCenterHtml[] = R"HTML(<!DOCTYPE html>
<html lang="pt-BR"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>JARVIS Control Center</title>
<style>
:root{--bg:#04080f;--card:#0b1424;--acc:#00d4ff;--txt:#e6f7ff;--mut:#7a9bb5;}
body{margin:0;background:var(--bg);color:var(--txt);font-family:system-ui,Segoe UI,sans-serif;padding:16px;}
h1{color:var(--acc);letter-spacing:2px;margin:0 0 12px;font-size:1.3rem;}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(280px,1fr));gap:14px;max-width:1080px;margin:auto;}
.card{background:var(--card);border:1px solid #15314d;border-radius:12px;padding:14px;box-shadow:0 0 24px rgba(0,212,255,.08);}
label{display:block;font-size:.82rem;color:var(--mut);margin:8px 0 4px;}
select,input,button{width:100%;padding:8px;border-radius:8px;border:1px solid #1e4266;background:#07101d;color:var(--txt);box-sizing:border-box;}
button{background:linear-gradient(90deg,#0088cc,#00d4ff);color:#00121f;font-weight:700;cursor:pointer;margin-top:10px;border:none;}
.row{display:flex;gap:8px;} .stat{font-family:monospace;font-size:.85rem;line-height:1.5;}
</style></head><body>
<div class="grid">
<div class="card"><h1>J.A.R.V.I.S CONTROL CENTER</h1><div id="status" class="stat">Carregando telemetria...</div>
<label>Admin Token</label><input id="tok" type="password" value="jarvis-admin"></div>
<div class="card"><h3>Avatar & Tema</h3>
<label>Avatar</label><select id="avatar">
<option value="0">Original StackChan</option><option value="1" selected>JARVIS Orb</option>
<option value="2">JARVIS Reactor</option><option value="3">AI Neural Network</option>
<option value="4">Smiley AI</option><option value="5">Cyber Eye</option>
<option value="6">Audio Spectrum</option><option value="7">HAL Interface</option></select>
<label>Tema</label><select id="theme">
<option value="0">JARVIS Blue</option><option value="1">Arc Reactor</option><option value="2">Cyberpunk</option>
<option value="3">Matrix Green</option><option value="4">Ultron Red</option><option value="5">Purple AI</option>
<option value="6">Golden AI</option><option value="7">White Hologram</option>
<option value="8">AMOLED Black</option><option value="9">Rainbow Dynamic</option></select>
<label>Brilho (%)</label><input id="bright" type="range" min="10" max="100" value="85">
<button onclick="saveCfg()">Aplicar Configuracoes</button></div>
<div class="card"><h3>Interacao & Sistema</h3>
<label>Estado Visual</label><select id="state">
<option value="1">IDLE</option><option value="2">LISTENING</option><option value="3">THINKING</option>
<option value="4">SPEAKING</option><option value="5">SUCCESS</option><option value="6">ERROR</option>
<option value="12">MUSIC</option><option value="8">SLEEPING</option></select>
<label>Mensagem na Tela</label><input id="msg" placeholder="Todos os sistemas operacionais.">
<div class="row"><button onclick="sendState()">Estado</button><button onclick="sayMsg()">Enviar</button></div>
<div class="row"><button onclick="post('/api/sleep',{})">Repouso</button><button onclick="post('/api/reboot',{})">Reiniciar</button></div>
</div></div>
<script>
const hdr=()=>({'Content-Type':'application/json','X-Jarvis-Token':document.getElementById('tok').value});
async function post(u,b){await fetch(u,{method:'POST',headers:hdr(),body:JSON.stringify(b)});refresh();}
async function refresh(){try{const r=await fetch('/api/status');const j=await r.json();
document.getElementById('status').innerText=`FW: ${j.version}\nIP: ${j.ip} | WiFi: ${j.ssid} (${j.rssi} dBm)\nHeap: ${j.free_heap_kb} KB | PSRAM: ${j.free_psram_kb} KB\nBat: ${j.battery}% | Uptime: ${j.uptime_s}s\nAvatar: ${j.avatar_name} | Tema: ${j.theme_name}`;
document.getElementById('avatar').value=j.avatar;document.getElementById('theme').value=j.theme;document.getElementById('bright').value=j.brightness;}catch(e){}}
function saveCfg(){post('/api/config',{avatar:+avatar.value,theme:+theme.value,brightness:+bright.value});}
function sendState(){post('/api/state',{state:+state.value});}
function sayMsg(){post('/api/say',{text:msg.value});}
refresh();setInterval(refresh,4000);
</script></body></html>)HTML";

static bool checkAuth(httpd_req_t* req)
{
    char tok[64] = {0};
    if (httpd_req_get_hdr_value_str(req, "X-Jarvis-Token", tok, sizeof(tok)) != ESP_OK) {
        return false;
    }
    return ConfigStore::instance().getAdminToken() == tok;
}

static esp_err_t readBody(httpd_req_t* req, std::string& out)
{
    if (req->content_len <= 0 || req->content_len > 2048) {
        return ESP_ERR_INVALID_SIZE;
    }
    out.resize(req->content_len);
    int rec = httpd_req_recv(req, out.data(), req->content_len);
    if (rec <= 0) return ESP_FAIL;
    out.resize(rec);
    return ESP_OK;
}

static esp_err_t handleRoot(httpd_req_t* req)
{
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    return httpd_resp_send(req, kControlCenterHtml, HTTPD_RESP_USE_STRLEN);
}

static esp_err_t handleStatus(httpd_req_t* req)
{
    const auto& cfg = ConfigStore::instance().get();
    auto& wifi      = WifiManager::GetInstance();
    JsonDocument doc;
    doc["firmware"]      = FIRMWARE_NAME;
    doc["version"]       = JARVIS_VERSION;
    doc["upstream"]      = UPSTREAM_COMMIT;
    doc["ssid"]          = wifi.IsConnected() ? wifi.GetSsid() : "";
    doc["ip"]            = wifi.IsConnected() ? wifi.GetIpAddress() : "0.0.0.0";
    doc["rssi"]          = wifi.GetRssi();
    doc["battery"]       = GetHAL().getBatteryLevel();
    doc["charging"]      = GetHAL().isBatteryCharging();
    doc["uptime_s"]      = GetHAL().millis() / 1000;
    doc["free_heap_kb"]  = esp_get_free_heap_size() / 1024;
    doc["free_psram_kb"] = heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024;
    doc["avatar"]        = static_cast<int>(cfg.avatar);
    doc["avatar_name"]   = avatarToString(cfg.avatar);
    doc["theme"]         = static_cast<int>(cfg.theme);
    doc["theme_name"]    = themeToString(cfg.theme);
    doc["brightness"]    = cfg.brightness;
    doc["motion"]        = cfg.motionEnabled;
    doc["camera_priv"]   = cfg.cameraPrivacyMode;
    doc["ai_provider"]   = aiProviderToString(cfg.aiProvider);
    doc["wake_word"]     = cfg.wakeWord;
    doc["api_key_set"]   = ConfigStore::instance().hasApiKey();  // Never expose raw key!

    std::string body;
    serializeJson(doc, body);
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, body.c_str(), body.size());
}

static esp_err_t handleConfigPost(httpd_req_t* req)
{
    if (!checkAuth(req)) {
        httpd_resp_send_err(req, HTTPD_401_UNAUTHORIZED, "Invalid X-Jarvis-Token");
        return ESP_OK;
    }
    std::string body;
    if (readBody(req, body) != ESP_OK) {
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Bad body");
        return ESP_OK;
    }
    JsonDocument doc;
    if (deserializeJson(doc, body) != DeserializationError::Ok) {
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid JSON");
        return ESP_OK;
    }

    auto& cfg = ConfigStore::instance().get();
    if (doc["avatar"].is<int>()) {
        int a = doc["avatar"].as<int>();
        if (a >= 0 && a < static_cast<int>(AvatarId::Count)) cfg.avatar = static_cast<AvatarId>(a);
    }
    if (doc["theme"].is<int>()) {
        int t = doc["theme"].as<int>();
        if (t >= 0 && t < static_cast<int>(ThemeId::Count)) cfg.theme = static_cast<ThemeId>(t);
    }
    if (doc["brightness"].is<int>()) {
        cfg.brightness = std::clamp(doc["brightness"].as<int>(), 10, 100);
        GetHAL().setBackLightBrightness(cfg.brightness, true);
    }
    if (doc["motion"].is<bool>()) cfg.motionEnabled = doc["motion"].as<bool>();
    if (doc["particle_count"].is<int>()) cfg.particleCount = std::clamp(doc["particle_count"].as<int>(), 16, 96);
    if (doc["anim_speed"].is<int>()) cfg.animSpeed = std::clamp(doc["anim_speed"].as<int>(), 50, 200);
    if (doc["wake_word"].is<const char*>()) {
        std::string w = doc["wake_word"].as<const char*>();
        if (!w.empty() && w.size() <= 48) cfg.wakeWord = std::move(w);
    }
    if (doc["api_key"].is<const char*>()) ConfigStore::instance().setApiKey(doc["api_key"].as<const char*>());

    ConfigStore::instance().save();
    if (ControlCenterServer::instance().onConfigChanged) {
        ControlCenterServer::instance().onConfigChanged();
    }

    httpd_resp_set_type(req, "application/json");
    return httpd_resp_sendstr(req, "{\"ok\":true}");
}

static esp_err_t handleStatePost(httpd_req_t* req)
{
    if (!checkAuth(req)) {
        httpd_resp_send_err(req, HTTPD_401_UNAUTHORIZED, "Unauthorized");
        return ESP_OK;
    }
    std::string body;
    if (readBody(req, body) == ESP_OK) {
        JsonDocument doc;
        if (deserializeJson(doc, body) == DeserializationError::Ok && doc["state"].is<int>()) {
            int s = doc["state"].as<int>();
            if (s >= 0 && s < static_cast<int>(JarvisState::Count)) {
                auto st = static_cast<JarvisState>(s);
                MotionEngine::instance().onStateChanged(st);
                if (ControlCenterServer::instance().onStateCommand) {
                    ControlCenterServer::instance().onStateCommand(st);
                }
            }
        }
    }
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_sendstr(req, "{\"ok\":true}");
}

static esp_err_t handleSayPost(httpd_req_t* req)
{
    if (!checkAuth(req)) {
        httpd_resp_send_err(req, HTTPD_401_UNAUTHORIZED, "Unauthorized");
        return ESP_OK;
    }
    std::string body;
    if (readBody(req, body) == ESP_OK) {
        JsonDocument doc;
        if (deserializeJson(doc, body) == DeserializationError::Ok && doc["text"].is<const char*>()) {
            if (ControlCenterServer::instance().onSayCommand) {
                ControlCenterServer::instance().onSayCommand(doc["text"].as<const char*>());
            }
        }
    }
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_sendstr(req, "{\"ok\":true}");
}

static esp_err_t handleSleepPost(httpd_req_t* req)
{
    if (!checkAuth(req)) {
        httpd_resp_send_err(req, HTTPD_401_UNAUTHORIZED, "Unauthorized");
        return ESP_OK;
    }
    if (ControlCenterServer::instance().onStateCommand) {
        ControlCenterServer::instance().onStateCommand(JarvisState::Sleeping);
    }
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_sendstr(req, "{\"ok\":true}");
}

static esp_err_t handleRebootPost(httpd_req_t* req)
{
    if (!checkAuth(req)) {
        httpd_resp_send_err(req, HTTPD_401_UNAUTHORIZED, "Unauthorized");
        return ESP_OK;
    }
    httpd_resp_set_type(req, "application/json");
    httpd_resp_sendstr(req, "{\"ok\":true,\"rebooting\":true}");
    GetHAL().delay(300);
    GetHAL().reboot();
    return ESP_OK;
}

ControlCenterServer& ControlCenterServer::instance()
{
    static ControlCenterServer srv;
    return srv;
}

bool ControlCenterServer::start()
{
    if (_running) return true;

    httpd_config_t config   = HTTPD_DEFAULT_CONFIG();
    config.server_port      = 80;
    config.max_uri_handlers = 12;
    config.stack_size       = 6144;

    httpd_handle_t server = nullptr;
    if (httpd_start(&server, &config) != ESP_OK) {
        ESP_LOGE(TAG, "Failed to start JARVIS Control Center HTTP server");
        return false;
    }

    const httpd_uri_t uris[] = {
        {"/", HTTP_GET, handleRoot, nullptr},
        {"/api/status", HTTP_GET, handleStatus, nullptr},
        {"/api/config", HTTP_POST, handleConfigPost, nullptr},
        {"/api/state", HTTP_POST, handleStatePost, nullptr},
        {"/api/say", HTTP_POST, handleSayPost, nullptr},
        {"/api/webhook", HTTP_POST, handleSayPost, nullptr},
        {"/api/sleep", HTTP_POST, handleSleepPost, nullptr},
        {"/api/reboot", HTTP_POST, handleRebootPost, nullptr},
    };
    for (const auto& u : uris) {
        httpd_register_uri_handler(server, &u);
    }

    _server_handle = server;
    _running       = true;
    ESP_LOGI(TAG, "JARVIS Control Center started on port 80");
    return true;
}

void ControlCenterServer::stop()
{
    if (!_running || !_server_handle) return;
    httpd_stop(static_cast<httpd_handle_t>(_server_handle));
    _server_handle = nullptr;
    _running       = false;
}

}  // namespace jarvis

#else

namespace jarvis {
ControlCenterServer& ControlCenterServer::instance()
{
    static ControlCenterServer srv;
    return srv;
}
bool ControlCenterServer::start() { _running = true; return true; }
void ControlCenterServer::stop() { _running = false; }
}  // namespace jarvis

#endif
