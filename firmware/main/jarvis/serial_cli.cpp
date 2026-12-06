/*
 * SPDX-FileCopyrightText: 2026 Duillio / m5stackChanJarvis Contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "serial_cli.h"
#include "jarvis_types.h"

#ifdef ESP_PLATFORM
#include <esp_heap_caps.h>
#include <esp_system.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <hal/hal.h>
#include <ssid_manager.h>
#include <wifi_manager.h>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <string>
#include <unistd.h>

namespace jarvis {

static void printStatus()
{
    auto& wifi      = WifiManager::GetInstance();
    const auto& cfg = ConfigStore::instance().get();
    uint32_t heapKb = esp_get_free_heap_size() / 1024;
    uint32_t upSec  = GetHAL().millis() / 1000;
    std::printf("[WIFI] Wi-Fi: %s | IP: %s | RSSI: %d | WAKE_WORD: %s | Heap: %lu KB | Uptime: %lus\n",
                wifi.IsConnected() ? wifi.GetSsid().c_str() : "OFFLINE",
                wifi.IsConnected() ? wifi.GetIpAddress().c_str() : "0.0.0.0", wifi.GetRssi(), cfg.wakeWord.c_str(),
                static_cast<unsigned long>(heapKb), static_cast<unsigned long>(upSec));
    std::fflush(stdout);
}

static void handleLine(const std::string& line)
{
    if (line == "JARVIS:STATUS" || line == "JARVIS:WIFI_STATUS") {
        printStatus();
    } else if (line.rfind("JARVIS:WAKE_SET:", 0) == 0) {
        std::string phrase = line.substr(16);
        if (!phrase.empty() && phrase.size() <= 48) {
            auto& store          = ConfigStore::instance();
            store.load();
            store.get().wakeWord = phrase;
            store.save();
            std::printf("[AVATAR] WAKE_WORD=%s (saved to NVS)\n", phrase.c_str());
            std::fflush(stdout);
        }
    } else if (line.rfind("JARVIS:WIFI_SET:", 0) == 0) {
        std::string rest = line.substr(16);
        auto sep         = rest.find(':');
        if (sep != std::string::npos && sep > 0) {
            std::string ssid = rest.substr(0, sep);
            std::string pass = rest.substr(sep + 1);
            SsidManager::GetInstance().AddSsid(ssid, pass);
            std::printf("[WIFI] Wi-Fi: %s saved to NVS. Rebooting to connect...\n", ssid.c_str());
            std::fflush(stdout);
            vTaskDelay(pdMS_TO_TICKS(500));
            esp_restart();
        }
    }
}

static void serialCliTask(void*)
{
    // Non-blocking stdin reads so USB-Serial-JTAG console never stalls
    int flags = fcntl(STDIN_FILENO, F_GETFL, 0);
    if (flags >= 0) {
        fcntl(STDIN_FILENO, F_SETFL, flags | O_NONBLOCK);
    }

    std::string buf;
    buf.reserve(128);
    char ch = 0;

    while (true) {
        ssize_t n = read(STDIN_FILENO, &ch, 1);
        if (n > 0) {
            if (ch == '\n' || ch == '\r') {
                if (!buf.empty()) {
                    handleLine(buf);
                    buf.clear();
                }
            } else if (buf.size() < 120) {
                buf.push_back(ch);
            }
        } else {
            vTaskDelay(pdMS_TO_TICKS(40));
        }
    }
}

void startSerialCli()
{
    static bool started = false;
    if (started) return;
    started = true;
    xTaskCreatePinnedToCore(serialCliTask, "jarvis_cli", 4096, nullptr, 2, nullptr, 0);
}

}  // namespace jarvis

#else

namespace jarvis {
void startSerialCli() {}
}  // namespace jarvis

#endif
