#pragma once
#include "DebugState.h"
#include "DebugJson.h"
#include "SettingsStore.h"
#include "OtaRecovery.h"
#ifdef ARDUINO_ARCH_ESP32
#include <WiFi.h>
#include <ESPmDNS.h>
#include <Update.h>
#include <base64.h>
#include <esp_http_server.h>
#include <esp_ota_ops.h>
#include <esp_system.h>
#include "WebConfig.h"
#include "ControlConfig.h"
#include "DebugPage.h"
#endif

class WebDebug {
 public:
  void begin() {
#ifdef ARDUINO_ARCH_ESP32
    if (!WebConfig::kSsid[0] || strlen(WebConfig::kWebPassword) < 12 ||
        strlen(WebConfig::kWebPassword) > 128) {
      Serial.println("WEB: disabled; configure Wi-Fi and web password in WebConfig.local.h");
      return;
    }
    webRequired_ = true;
    auth_ = "Basic " + base64::encode(String(WebConfig::kWebUser) + ":" + WebConfig::kWebPassword);
    char token[33];
    snprintf(token, sizeof(token), "%08lx%08lx%08lx%08lx",
             (unsigned long)esp_random(), (unsigned long)esp_random(),
             (unsigned long)esp_random(), (unsigned long)esp_random());
    token_ = token;
    WiFi.mode(WIFI_STA);
    WiFi.setHostname(WebConfig::kHostname);
    WiFi.setAutoReconnect(true);
    WiFi.begin(WebConfig::kSsid, WebConfig::kWifiPassword);
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.stack_size = 8192;
    config.max_uri_handlers = 12;
    config.max_open_sockets = 3;
    config.lru_purge_enable = true;
    config.recv_wait_timeout = 3;
    config.send_wait_timeout = 2;
    if (httpd_start(&server_, &config) != ESP_OK) {
      Serial.println("WEB: HTTP server failed to start");
      WiFi.mode(WIFI_OFF);
      return;
    }
    route("/", HTTP_GET, page);
    route("/api/status", HTTP_GET, status);
    route("/api/stop", HTTP_POST, control);
    route("/api/disable", HTTP_POST, control);
    route("/api/enable", HTTP_POST, control);
    route("/api/update", HTTP_POST, upload);
    route("/api/restart", HTTP_POST, restart);
    route("/api/settings", HTTP_POST, settings);
    route("/api/events", HTTP_GET, events);
    route("/api/rollback", HTTP_POST, rollback);
    serverReady_ = true;
    // mDNS may fail before DHCP. serviceNetwork() retries after connection.
    Serial.println("WEB: Wi-Fi connecting; user=admin, address printed after DHCP");
#endif
  }

  DriveSettings loadSettings() { return store_.load(); }
  void beginRecovery() { recovery_.begin(); }
  void tickRecovery(bool motorReady) { recovery_.tick(millis(), motorReady && ready()); }
  bool otaPending() const { return recovery_.pending(); }
  bool recoveryFailed() const { return recovery_.failed(); }
  bool canRollback() const { return recovery_.canRollback(); }
  bool ready() const {
#ifdef ARDUINO_ARCH_ESP32
    return !webRequired_ || (serverReady_ && WiFi.status() == WL_CONNECTED);
#else
    return true;
#endif
  }
  void addEvent(EventCode code, int value = 0) {
    lock(); events_.append(millis(), code, value); unlock();
  }
  bool takeSettings(DriveSettings& settings) {
    lock(); const bool pending = settingsPending_;
    if (pending) { settings = pendingSettings_; settingsPending_ = false; }
    unlock(); return pending;
  }
  bool beginSettingsChange() {
    lock();
    const bool allowed = !requests_.locked() && !settingsBusy_ && !settingsPending_;
    if (allowed) { settingsBusy_ = true; settingsStopped_ = false; }
    unlock(); return allowed;
  }
  bool settingsStopped() {
    lock(); const bool stopped = settingsStopped_; unlock(); return stopped;
  }
  void finishSettingsChange(const DriveSettings& config, bool saved) {
    lock();
    if (settingsBusy_ && settingsStopped_ && saved && config.valid()) {
      pendingSettings_ = config; settingsPending_ = true;
    }
    settingsBusy_ = false;
    unlock();
  }
  bool controlLocked() {
    lock(); const bool blocked = requests_.locked() || settingsBusy_; unlock(); return blocked;
  }

  // Only the motor loop calls these. HTTP handlers never touch motors/BP32.
  DebugRequests::Action takeAction() {
    lock(); const auto action = requests_.take(); unlock(); return action;
  }
  void requestAction(DebugRequests::Action action) {
    lock();
    if (!requests_.locked() || action != DebugRequests::Enable) requests_.request(action);
    unlock();
  }
  void requestMaintenance() {
    lock(); requests_.lockForMaintenance(); unlock();
  }
  bool stoppedForMaintenance() {
    lock(); const bool value = requests_.stopped(); unlock(); return value;
  }
  bool maintenance() {
    lock(); const bool value = requests_.locked(); unlock(); return value;
  }
  void publish(const DebugSnapshot& snapshot) {
    lock();
    if (snapshot.connected != snapshot_.connected) events_.append(snapshot.uptime, EventCode::Connected, snapshot.connected);
    if (snapshot.appliedBrake != snapshot_.appliedBrake) events_.append(snapshot.uptime, EventCode::Brake, snapshot.appliedBrake);
    if (snapshot.armed != snapshot_.armed) events_.append(snapshot.uptime, EventCode::Armed, snapshot.armed);
    if (snapshot.otaPending && !snapshot_.otaPending) events_.append(snapshot.uptime, EventCode::Trial);
    if (!snapshot.otaPending && snapshot_.otaPending) events_.append(snapshot.uptime, EventCode::Confirmed);
    snapshot_ = snapshot;
    if (settingsBusy_ && !snapshot.armed && snapshot.appliedDrive == 0 && snapshot.appliedSteer == 0 && snapshot.appliedBrake == 0)
      settingsStopped_ = true;
    if (!snapshot.motorsAllowed && snapshot.appliedDrive == 0 && snapshot.appliedSteer == 0 && snapshot.appliedBrake == 0)
      requests_.acknowledgeStopped();
    unlock();
  }
  void serviceNetwork() {
#ifdef ARDUINO_ARCH_ESP32
    if (!server_ || uint32_t(millis() - lastNetworkCheck_) < 5000) return;
    lastNetworkCheck_ = millis();
    const bool connected = WiFi.status() == WL_CONNECTED;
    if (connected && !hadWifi_) {
      Serial.printf("WEB: http://%s/ or http://rc-car.local/\n", WiFi.localIP().toString().c_str());
      if (!mdnsReady_) {
        mdnsReady_ = MDNS.begin(WebConfig::kHostname);
        if (mdnsReady_) MDNS.addService("http", "tcp", 80);
      }
    }
    hadWifi_ = connected;
#endif
  }

 private:
  SettingsStore store_;
  OtaRecovery recovery_;
  EventLog events_;
  DriveSettings pendingSettings_;
  bool settingsPending_ = false, settingsBusy_ = false, settingsStopped_ = false;
  DebugRequests requests_;
  DebugSnapshot snapshot_;
#ifdef ARDUINO_ARCH_ESP32
  portMUX_TYPE mux_ = portMUX_INITIALIZER_UNLOCKED;
  void lock() { portENTER_CRITICAL(&mux_); }
  void unlock() { portEXIT_CRITICAL(&mux_); }
  httpd_handle_t server_ = nullptr;
  String auth_, token_;
  uint32_t lastNetworkCheck_ = 0;
  bool hadWifi_ = false, mdnsReady_ = false;
  bool webRequired_ = false, serverReady_ = false;

  void route(const char* uri, httpd_method_t method, esp_err_t (*handler)(httpd_req_t*)) {
    httpd_uri_t definition = {};
    definition.uri = uri; definition.method = method;
    definition.handler = handler; definition.user_ctx = this;
    httpd_register_uri_handler(server_, &definition);
  }
  static WebDebug& self(httpd_req_t* req) { return *static_cast<WebDebug*>(req->user_ctx); }
  static esp_err_t reply(httpd_req_t* req, const char* code, const char* text) {
    httpd_resp_set_status(req, code);
    httpd_resp_set_type(req, "text/plain; charset=utf-8");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_send(req, text, HTTPD_RESP_USE_STRLEN);
  }
  static bool headerEquals(httpd_req_t* req, const char* name, const String& expected) {
    const size_t length = httpd_req_get_hdr_value_len(req, name);
    if (length != expected.length() || length > 256) return false;
    char value[257];
    if (httpd_req_get_hdr_value_str(req, name, value, sizeof(value)) != ESP_OK) return false;
    unsigned difference = 0;
    for (size_t i = 0; i < length; ++i) difference |= value[i] ^ expected[i];
    return difference == 0;
  }
  static bool authorized(httpd_req_t* req, bool mutation = false) {
    auto& app = self(req);
    if (!headerEquals(req, "Authorization", app.auth_)) {
      httpd_resp_set_hdr(req, "WWW-Authenticate", "Basic realm=\"RC car\"");
      reply(req, "401 Unauthorized", "Bejelentkezes szukseges."); return false;
    }
    // Cross-origin pages cannot read the token or send this custom header
    // without a preflight, for which this server does not enable CORS.
    if (mutation && !headerEquals(req, "X-RC-Token", app.token_)) {
      reply(req, "403 Forbidden", "Hibas munkamenet. Toltsd ujra az oldalt."); return false;
    }
    return true;
  }
  static esp_err_t page(httpd_req_t* req) {
    if (!authorized(req)) return ESP_FAIL;
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    httpd_resp_set_hdr(req, "X-Frame-Options", "DENY");
    httpd_resp_set_hdr(req, "X-Content-Type-Options", "nosniff");
    return httpd_resp_send(req, kDebugPage, sizeof(kDebugPage) - 1);
  }
  static esp_err_t status(httpd_req_t* req) {
    if (!authorized(req)) return ESP_FAIL;
    auto& app = self(req);
    app.lock(); DebugSnapshot s = app.snapshot_; s.maintenance = app.requests_.locked(); app.unlock();
    if (uint32_t(millis() - s.battery.timestampMs) >= BatteryConfig::STALE_AFTER_MS)
      s.battery.valid = false;
    char json[2600];
    if (!formatDebugJson(json, sizeof(json), s, app.token_.c_str(), WiFi.localIP().toString().c_str(),
                         WiFi.RSSI(), ESP.getFreeHeap(), esp_reset_reason()))
      return reply(req, "500 Internal Server Error", "Tul nagy allapotvalasz.");
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_send(req, json, HTTPD_RESP_USE_STRLEN);
  }
  static esp_err_t control(httpd_req_t* req) {
    if (!authorized(req, true)) return ESP_FAIL;
    auto& app = self(req);
    DebugRequests::Action action = DebugRequests::Stop;
    if (strcmp(req->uri, "/api/disable") == 0) action = DebugRequests::Disable;
    if (strcmp(req->uri, "/api/enable") == 0) action = DebugRequests::Enable;
    app.lock(); const bool locked = app.requests_.locked();
    app.unlock();
    if (locked && action == DebugRequests::Enable)
      return reply(req, "409 Conflict", "Frissitesi zarolas aktiv. Inditsd ujra az ESP32-t.");
    app.requestAction(action);
    return reply(req, "202 Accepted", "Parancs fogadva. Engedelyezes utan uj A szukseges.");
  }
  bool stopForMaintenance() {
    requestMaintenance();
    const uint32_t start = millis();
    while (uint32_t(millis() - start) < 1500) {
      if (stoppedForMaintenance()) return true;
      delay(1);
    }
    return false;
  }
  static esp_err_t upload(httpd_req_t* req) {
    if (!authorized(req, true)) return ESP_FAIL;
    auto& app = self(req);
    app.lock(); const bool pending = app.snapshot_.otaPending; app.unlock();
    if (pending) return reply(req, "409 Conflict", "OTA inditasi ellenorzes folyamatban; varj 30 masodpercet.");
    const esp_partition_t* partition = esp_ota_get_next_update_partition(nullptr);
    if (!partition || req->content_len < 32 || req->content_len > partition->size)
      return reply(req, "400 Bad Request", "Hibas meret vagy nincs elegendo OTA particio.");
    if (!self(req).stopForMaintenance())
      return reply(req, "503 Service Unavailable", "A motorleallitas nem igazolt. Nincs frissites.");
    app.addEvent(EventCode::OtaStart);
    if (!Update.begin(req->content_len, U_FLASH))
      return reply(req, "500 Internal Server Error", "OTA inditasi hiba. Motorok zarolva; inditsd ujra.");
    uint8_t buffer[1024];
    size_t remaining = req->content_len;
    const uint32_t start = millis();
    while (remaining) {
      const int count = httpd_req_recv(req, reinterpret_cast<char*>(buffer),
                                      remaining < sizeof(buffer) ? remaining : sizeof(buffer));
      if (count <= 0 || uint32_t(millis() - start) > 120000 ||
          Update.write(buffer, count) != static_cast<size_t>(count)) {
        app.addEvent(EventCode::OtaError);
        Update.abort();
        return reply(req, "400 Bad Request", "OTA megszakadt vagy hibas fajl. Motorok zarolva; inditsd ujra.");
      }
      remaining -= count;
      delay(1);
    }
    if (!Update.end()) {
      app.addEvent(EventCode::OtaError);
      Update.abort();
      return reply(req, "400 Bad Request", "Ervenytelen firmware. Motorok zarolva; inditsd ujra.");
    }
    app.addEvent(EventCode::OtaReady);
    reply(req, "200 OK", "Sikeres frissites. Az ESP32 ujraindul; utana uj A szukseges.");
    delay(250); ESP.restart(); return ESP_OK;
  }
  static esp_err_t settings(httpd_req_t* req) {
    if (!authorized(req, true)) return ESP_FAIL;
    auto& app = self(req);
    if (app.maintenance()) return reply(req, "409 Conflict", "Frissitesi zarolas aktiv.");
    if (req->content_len < 1 || req->content_len > 255)
      return reply(req, "400 Bad Request", "Hibas beallitasmeret.");
    char body[256]; size_t received = 0;
    while (received < req->content_len) {
      int n = httpd_req_recv(req, body + received, req->content_len - received);
      if (n <= 0) return reply(req, "400 Bad Request", "Hianyos beallitasok.");
      received += n;
    }
    body[received] = 0;
    DriveSettings config;
    if (strlen(body) != received || !parseDriveSettings(body, config))
      return reply(req, "400 Bad Request", "Ervenytelen beallitasok; semmi nem valtozott.");
    if (!app.beginSettingsChange()) return reply(req, "409 Conflict", "Masik beallitas/frissites folyamatban.");
    const uint32_t start = millis(); bool stopped = false;
    while (uint32_t(millis() - start) < 1500) {
      stopped = app.settingsStopped();
      if (stopped) break;
      delay(1);
    }
    bool saved = stopped && app.store_.save(config);
    app.finishSettingsChange(config, saved);
    if (!saved) return reply(req, "503 Service Unavailable", "Nem sikerult menteni; elozo beallitasok maradtak. Uj A kell.");
    app.addEvent(EventCode::Settings);
    return reply(req, "200 OK", "Mentve. A motorok lealltak; alaphelyzet + uj A szukseges.");
  }
  static esp_err_t events(httpd_req_t* req) {
    if (!authorized(req)) return ESP_FAIL;
    auto& app = self(req);
    // Copy the bounded ring once so its order remains stable while streaming.
    LogEvent copy[EventLog::kCapacity];
    app.lock(); const size_t count = app.events_.size();
    for (size_t i = 0; i < count; ++i) copy[i] = app.events_.at(i);
    app.unlock();
    httpd_resp_set_type(req, "text/csv; charset=utf-8");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    httpd_resp_set_hdr(req, "Content-Disposition", "attachment; filename=rc-car-events.csv");
    if (httpd_resp_send_chunk(req, "sequence,uptime_ms,event,value,reason\n", HTTPD_RESP_USE_STRLEN) != ESP_OK) return ESP_FAIL;
    for (size_t i = 0; i < count; ++i) {
      char line[160];
      snprintf(line, sizeof(line), "%lu,%lu,%s,%d,%s\n", (unsigned long)copy[i].sequence,
               (unsigned long)copy[i].ms, eventName(copy[i].code), copy[i].value,
               copy[i].code == EventCode::Stop ? stopReasonName(static_cast<StopReason>(copy[i].value)) : "");
      if (httpd_resp_send_chunk(req, line, HTTPD_RESP_USE_STRLEN) != ESP_OK) return ESP_FAIL;
    }
    return httpd_resp_send_chunk(req, nullptr, 0);
  }
  static esp_err_t rollback(httpd_req_t* req) {
    if (!authorized(req, true)) return ESP_FAIL;
    if (!esp_ota_check_rollback_is_possible())
      return reply(req, "409 Conflict", "Nincs visszaallithato elozo firmware.");
    if (!self(req).stopForMaintenance())
      return reply(req, "503 Service Unavailable", "A motorleallitas nem igazolt.");
    const auto previous = esp_ota_get_next_update_partition(nullptr);
    if (!previous || esp_ota_set_boot_partition(previous) != ESP_OK)
      return reply(req, "500 Internal Server Error", "Visszaallitas sikertelen; motorok zarolva.");
    self(req).addEvent(EventCode::Rollback);
    reply(req, "200 OK", "Elozo firmware kivalasztva. Az ESP32 ujraindul.");
    delay(250); ESP.restart(); return ESP_OK;
  }
  static esp_err_t restart(httpd_req_t* req) {
    if (!authorized(req, true)) return ESP_FAIL;
    if (!self(req).stopForMaintenance())
      return reply(req, "503 Service Unavailable", "A motorleallitas nem igazolt.");
    reply(req, "200 OK", "Az ESP32 ujraindul.");
    delay(250); ESP.restart(); return ESP_OK;
  }
#else
  void lock() {}
  void unlock() {}
#endif
};
