#pragma once
// Settings for the always-on MicroClimate firmware.
// Wi-Fi credentials stay in your existing src/password.h (ssid, password).

#define HOSTNAME             "microclimate"   // reachable at http://microclimate.local
#define NTP_SERVER_1         "pool.ntp.org"
#define NTP_SERVER_2         "time.google.com"
#define TZ_STRING            "AWST-8"         // Perth, only used for printing local time to Serial

#define SAMPLE_INTERVAL_S    60UL             // one reading every minute (keep GAP_S in index.html at about 3x this)
#define HEARTBEAT_TIMEOUT_S  90UL             // PC counts as off after this long without a heartbeat
#define PC_CHECKPOINT_S      300UL            // while the PC is on, update the saved end time this often

#define DEFAULT_MAX_POINTS   1500UL           // used when the request has no ?max=
#define MAX_QUERY_DAYS       90UL             // longest window one request may cover (long windows are slow to read at 1 reading/min)

#define DATA_DIR             "/data"          // day files: /data/YYYYMMDD.csv (UTC day)
#define PC_LOG_PATH          "/data/pc.csv"   // PC-on periods, fixed-width lines "start,end"

#define MIN_VALID_EPOCH      1700000000UL     // any time before this means the clock was never set