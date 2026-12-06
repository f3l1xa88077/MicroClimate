#pragma once
// HTTP server: serves the dashboard files from the SD card and the JSON API the dashboard calls.
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include "logger.h"

WebServer server(80);

// Buffers small writes into larger chunks so the response is not sent one row at a time.
struct Out {
  WebServer* s;
  char buf[1024];
  size_t n;
  explicit Out(WebServer* srv) : s(srv), n(0) {}
  void flush() { if (n) { s->sendContent(buf, n); n = 0; } }
  void put(const char* p, size_t len) {
    if (n + len > sizeof(buf)) flush();
    if (len > sizeof(buf)) { s->sendContent(p, len); return; }
    memcpy(buf + n, p, len);
    n += len;
  }
  void put(const char* p) { put(p, strlen(p)); }
};

static uint32_t arg_u32(const char* name, uint32_t def) {
  if (!server.hasArg(name)) return def;
  return (uint32_t)strtoul(server.arg(name).c_str(), nullptr, 10);
}

static void begin_json_stream() {
  server.sendHeader("Cache-Control", "no-store");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "application/json", "");
}

// "t,temp,hum,pres" -> {"t":..,"temp":..,"hum":..,"pres":..}. Old rows with a 5th column are accepted and the extra column is dropped.
// Returns false for the header or a bad line.
static bool row_to_json(char* line, uint32_t& t, char* out, size_t outsz) {
  char* save = nullptr;
  char* f[5];
  int i = 0;
  for (char* p = strtok_r(line, ",\r\n", &save); p && i < 5; p = strtok_r(nullptr, ",\r\n", &save)) f[i++] = p;
  if (i < 4) return false;
  char* e = nullptr;
  unsigned long tt = strtoul(f[0], &e, 10);
  if (e == f[0] || *e != 0) return false;
  t = (uint32_t)tt;
  snprintf(out, outsz, "{\"t\":%lu,\"temp\":%s,\"hum\":%s,\"pres\":%s}", tt, f[1], f[2], f[3]);
  return true;
}

// GET /api/data?from=&to=&max=      readings in the window, thinned to about max points
// GET /api/data?last=1              the newest reading only
static void handle_data() {
  if (server.hasArg("last")) {
    char b[128] = "[]";
    if (g_latest.valid) {
      snprintf(b, sizeof(b), "[{\"t\":%lu,\"temp\":%.2f,\"hum\":%.1f,\"pres\":%.1f}]",
               (unsigned long)g_latest.t, g_latest.temp, g_latest.hum, g_latest.pres);
    }
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", b);
    return;
  }

  uint32_t now  = now_s();
  uint32_t to   = arg_u32("to", now);
  uint32_t from = arg_u32("from", to > 86400UL ? to - 86400UL : 0);
  uint32_t mx   = arg_u32("max", DEFAULT_MAX_POINTS);
  if (mx < 10) mx = 10;
  if (mx > 5000) mx = 5000;
  if (from > to) { server.send(400, "application/json", "{\"error\":\"from is after to\"}"); return; }
  if (to - from > MAX_QUERY_DAYS * 86400UL) from = to - MAX_QUERY_DAYS * 86400UL;

  uint32_t rows   = (to - from) / SAMPLE_INTERVAL_S + 1;
  uint32_t stride = (rows + mx - 1) / mx;
  if (stride < 1) stride = 1;

  begin_json_stream();
  Out o(&server);
  o.put("[");
  bool first = true;
  uint32_t k = 0;
  char lastjs[112];
  bool lastEmitted = true;

  for (uint32_t d = from / 86400UL; d <= to / 86400UL; d++) {
    char path[40];
    day_path(d * 86400UL, path, sizeof(path));
    File f = SD.open(path, FILE_READ);
    if (!f) continue;
    char line[80];
    bool pastEnd = false;
    while (f.available()) {
      size_t n = f.readBytesUntil('\n', line, sizeof(line) - 1);
      line[n] = 0;
      uint32_t t;
      char js[112];
      if (!row_to_json(line, t, js, sizeof(js))) continue;
      if (t < from) continue;
      if (t > to) { pastEnd = true; break; }
      if ((k++ % stride) == 0) {
        if (!first) o.put(",");
        o.put(js);
        first = false;
        lastEmitted = true;
      } else {
        strcpy(lastjs, js);
        lastEmitted = false;
      }
    }
    f.close();
    if (pastEnd) break;
  }
  if (!lastEmitted) {          // always include the newest row so the chart reaches the live edge
    o.put(",");
    o.put(lastjs);
  }
  o.put("]");
  o.flush();
  server.sendContent("");       // ends the chunked response
}

// GET /api/pc?from=&to=     PC-on periods overlapping the window; the open one has "e":null
static void handle_pc() {
  uint32_t now  = now_s();
  uint32_t to   = arg_u32("to", now);
  uint32_t from = arg_u32("from", to > 7 * 86400UL ? to - 7 * 86400UL : 0);

  begin_json_stream();
  Out o(&server);
  o.put("[");
  bool first = true;
  File f = SD.open(PC_LOG_PATH, FILE_READ);
  if (f) {
    char line[48];
    uint32_t idx = 0;                       // lines are fixed width (22 bytes), so position = index * 22
    while (f.available()) {
      size_t n = f.readBytesUntil('\n', line, sizeof(line) - 1);
      line[n] = 0;
      uint32_t pos = idx++ * 22;
      unsigned long s, e;
      if (sscanf(line, "%lu,%lu", &s, &e) != 2) continue;
      bool openNow = g_pc_open && pos == g_pc_line_pos;
      if ((uint32_t)s > to) continue;
      if (!openNow && (uint32_t)e < from) continue;
      char js[64];
      if (openNow) snprintf(js, sizeof(js), "{\"s\":%lu,\"e\":null}", s);
      else         snprintf(js, sizeof(js), "{\"s\":%lu,\"e\":%lu}", s, e);
      if (!first) o.put(",");
      o.put(js);
      first = false;
    }
    f.close();
  }
  o.put("]");
  o.flush();
  server.sendContent("");
}

// GET or POST /api/heartbeat   sent by the PC every 30 s
static void handle_heartbeat() {
  pc_heartbeat();
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", "{\"ok\":true}");
}

// ---------------------------------------------------------------- static files from the SD card
static const char* mime_for(const String& p) {
  if (p.endsWith(".html")) return "text/html";
  if (p.endsWith(".woff2")) return "font/woff2";
  if (p.endsWith(".ttf"))   return "font/ttf";
  if (p.endsWith(".css"))   return "text/css";
  if (p.endsWith(".js"))    return "application/javascript";
  if (p.endsWith(".json"))  return "application/json";
  if (p.endsWith(".csv"))   return "text/csv";
  if (p.endsWith(".ico"))   return "image/x-icon";
  return "application/octet-stream";
}

static bool serve_file(String path) {
  if (path.indexOf("..") >= 0) return false;
  if (path.endsWith("/")) path += "index.html";
  if (!SD.exists(path)) return false;
  File f = SD.open(path, FILE_READ);
  if (!f) return false;
  if (f.isDirectory()) { f.close(); return false; }
  server.sendHeader("Cache-Control", path.endsWith(".html") ? "no-cache" : "max-age=86400");
  server.streamFile(f, mime_for(path));
  f.close();
  return true;
}

static void web_begin() {
  server.on("/", HTTP_GET, []() {
    if (!serve_file("/")) server.send(404, "text/plain", "index.html not found on the SD card");
  });
  server.on("/api/data", HTTP_GET, handle_data);
  server.on("/api/pc", HTTP_GET, handle_pc);
  server.on("/api/heartbeat", HTTP_ANY, handle_heartbeat);
  server.onNotFound([]() {
    if (!serve_file(server.uri())) server.send(404, "text/plain", "Not found");
  });
  server.begin();
}

// Starts http://HOSTNAME.local once Wi-Fi is actually connected (call every loop; it only acts once).
static void mdns_check() {
  static bool started = false;
  if (started || WiFi.status() != WL_CONNECTED) return;
  if (MDNS.begin(HOSTNAME)) {
    MDNS.addService("http", "tcp", 80);
    started = true;
    Serial.println("mDNS started: http://" HOSTNAME ".local/");
  }
}