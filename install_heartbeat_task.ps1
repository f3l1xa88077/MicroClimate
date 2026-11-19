# Run this ONCE (right-click > Run with PowerShell, or run it in a PowerShell window).
# It registers a Task Scheduler task that starts heartbeat.ps1 hidden every time you log in.
# heartbeat.ps1 must be in the same folder as this file, and that folder should not move afterwards.

$script = Join-Path $PSScriptRoot "heartbeat.ps1"
if (-not (Test-Path $script)) { Write-Host "heartbeat.ps1 not found next to this script."; exit 1 }

$action   = New-ScheduledTaskAction -Execute "powershell.exe" `
            -Argument "-WindowStyle Hidden -ExecutionPolicy Bypass -File `"$script`""
$trigger  = New-ScheduledTaskTrigger -AtLogOn -User $env:USERNAME
$settings = New-ScheduledTaskSettingsSet -AllowStartIfOnBatteries -DontStopIfGoingOnBatteries `
            -ExecutionTimeLimit ([TimeSpan]::Zero)     # no time limit (the default would kill it after 72 hours)

Register-ScheduledTask -TaskName "MicroClimate Heartbeat" -Action $action -Trigger $trigger `
    -Settings $settings -Description "Sends a heartbeat to the MicroClimate ESP32 every 30 s" -Force | Out-Null
Start-ScheduledTask -TaskName "MicroClimate Heartbeat"
Write-Host "Installed and started. To remove it later:"
Write-Host '  Unregister-ScheduledTask -TaskName "MicroClimate Heartbeat" -Confirm:$false'
