#pragma once
// SD card logging: readings (one CSV file per UTC day) and PC-on intervals.
#include <Arduino.h>
#include <FS.h>
#include <SD.h>
#include <math.h>
#include <time.h>
#include "config.h"

// ---------------------------------------------------------------- time helpers
static inline uint32_t now_s()     { return (uint32_t)time(nullptr); }
static inline bool     time_valid() { return now_s() > MIN_VALID_EPOCH; }

// ---------------------------------------------------------------- readings
struct Reading {
  uint32_t t;                // Unix epoch seconds, UTC
  float temp, hum, pres;     // degrees C, % relative humidity, hPa
  uint32_t voc;              // raw gas resistance in ohms (unit still to be decided)
  bool valid;
};

static Reading g_latest = {0, 0, 0, 0, 0, false};

// "/data/YYYYMMDD.csv" for the UTC day containing t
static void day_path(uint32_t t, char* out, size_t n) {
  time_t tt = (time_t)t;
  struct tm tm;
  gmtime_r(&tt, &tm);
  snprintf(out, n, DATA_DIR "/%04d%02d%02d.csv", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday);
}

static void logger_begin() {
  if (!SD.exists(DATA_DIR)) SD.mkdir(DATA_DIR);
}

// Appends one row to today's file. Opens and closes the file each time so a power cut loses at most one row.
static bool log_reading(const Reading& r) {
  if (!isfinite(r.temp) || !isfinite(r.hum) || !isfinite(r.pres)) return false;
  char path[40];
  day_path(r.t, path, sizeof(path));
  bool fresh = !SD.exists(path);
  File f = SD.open(path, FILE_APPEND);
  if (!f) return false;
  if (fresh) f.println("t,temp,hum,pres,voc");
  f.printf("%lu,%.2f,%.1f,%.1f,%lu\n", (unsigned long)r.t, r.temp, r.hum, r.pres, (unsigned long)r.voc);
  f.close();
  g_latest = r;
  g_latest.valid = true;
  return true;
}

// After a reboot, restore the newest reading from the last lines of the most recent day file.
static void load_latest() {
  uint32_t now = now_s();
  for (int back = 0; back < 3 && !g_latest.valid; back++) {
    char path[40];
    day_path(now - (uint32_t)back * 86400UL, path, sizeof(path));
    File f = SD.open(path, FILE_READ);
    if (!f) continue;
    size_t sz = f.size();
    f.seek(sz > 128 ? sz - 128 : 0);
    char buf[129];
    size_t n = f.readBytes(buf, sizeof(buf) - 1);
    buf[n] = 0;
    f.close();
    char* end = buf + n;
    while (end > buf && (end[-1] == '\n' || end[-1] == '\r')) *--end = 0;
    char* nl = strrchr(buf, '\n');
    char* line = nl ? nl + 1 : buf;
    unsigned long t, voc;
    float a, b, c;
    if (sscanf(line, "%lu,%f,%f,%f,%lu", &t, &a, &b, &c, &voc) == 5) {
      g_latest = {(uint32_t)t, a, b, c, (uint32_t)voc, true};
    }
  }
}

// ---------------------------------------------------------------- PC-on tracking
// /data/pc.csv holds fixed-width lines "SSSSSSSSSS,EEEEEEEEEE\n" (22 bytes). The end time is updated
// in place while the PC is on, so a reboot or power cut leaves a sensible end time (at most 5 min stale).
static bool     g_pc_open = false;
static uint32_t g_pc_start = 0, g_pc_last = 0, g_pc_ckpt = 0, g_pc_line_pos = 0;

static void pc_write_end(uint32_t end) {
  File f = SD.open(PC_LOG_PATH, "r+");
  if (!f) return;
  f.seek(g_pc_line_pos + 11);
  f.printf("%010lu", (unsigned long)end);
  f.close();
}

static void pc_close() {
  if (!g_pc_open) return;
  pc_write_end(g_pc_last);
  g_pc_open = false;
}

// Called by POST /api/heartbeat
static void pc_heartbeat() {
  if (!time_valid()) return;
  uint32_t now = now_s();
  if (g_pc_open && now - g_pc_last > HEARTBEAT_TIMEOUT_S) pc_close();   // missed heartbeats: start a new interval
  if (!g_pc_open) {
    File f = SD.open(PC_LOG_PATH, FILE_APPEND);
    if (f) {
      g_pc_line_pos = f.size();
      f.printf("%010lu,%010lu\n", (unsigned long)now, (unsigned long)now);
      f.close();
      g_pc_open = true;
      g_pc_start = now;
      g_pc_ckpt = now;
    }
  }
  g_pc_last = now;
}

// Called every loop: closes the interval when heartbeats stop, and checkpoints the end time while on.
static void pc_tick() {
  if (!g_pc_open || !time_valid()) return;
  uint32_t now = now_s();
  if (now - g_pc_last > HEARTBEAT_TIMEOUT_S) {
    pc_close();
  } else if (now - g_pc_ckpt >= PC_CHECKPOINT_S) {
    pc_write_end(g_pc_last);
    g_pc_ckpt = now;
  }
}
