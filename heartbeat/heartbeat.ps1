# MicroClimate PC heartbeat.
# Tells the ESP32 "this PC is on" every 30 seconds so the dashboard can shade PC-on time.
# If the PC sleeps, shuts down or logs out, the heartbeats stop and the ESP32 marks the PC as off after about 90 s.

$Url             = "http://microclimate.local/api/heartbeat"   # use the ESP32's IP address here if the name does not resolve
$IntervalSeconds = 30

while ($true) {
    try {
        Invoke-RestMethod -Method Post -Uri $Url -TimeoutSec 3 | Out-Null
    } catch {
        # ESP32 unreachable (unplugged, Wi-Fi down): ignore and try again next time
    }
    Start-Sleep -Seconds $IntervalSeconds
}
