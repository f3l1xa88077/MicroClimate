#ifndef TIMED_H
#define TIMED_H

#include <WiFi.h>
#include "time.h"

void printLocalTime();

int is_new_day(tm prev_timeinfo);

#endif