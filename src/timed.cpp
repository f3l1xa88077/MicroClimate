#include "timed.h"

void printLocalTime() {
    struct tm timeinfo;
    if (!getLocalTime(&timeinfo)) {
        Serial.println("Failed to obtain time");
    }
    // Prints formatted date and time (e.g., Thursday, November 19 2026 11:21:00)
    Serial.println(&timeinfo, "%A, %B %d %Y %H:%M:%S");
}

int is_new_day(tm prev_timeinfo)
{
    struct tm timeinfo;
    if (!getLocalTime(&timeinfo)) {
        Serial.println("Failed to obtain time");
    }
    
    return (timeinfo.tm_yday == prev_timeinfo.tm_yday);

}