# Run this ONCE (right-click > Run with PowerShell, or run it in a PowerShell window).
# It registers a Task Scheduler task that starts heartbeat.ps1 hidden every time you log in.
# heartbeat.ps1 must be in the same folder as this file, and that folder should not move afterwards.

$script = Join-Path $PSScriptRoot "heartbeat.ps1"
$vbs    = Join-Path $PSScriptRoot "run-heartbeat.vbs"
if (-not (Test-Path $script)) { Write-Host "heartbeat.ps1 not found next to this script."; exit 1 }

$vbsContent = @"
Set shell = CreateObject("WScript.Shell")
shell.Run "powershell.exe -NoProfile -WindowStyle Hidden -ExecutionPolicy Bypass -File ""$script""", 0, False
"@
Set-Content -Path $vbs -Value $vbsContent -Encoding ASCII

$action   = New-ScheduledTaskAction -Execute "wscript.exe" -Argument "`"$vbs`""
$trigger  = New-ScheduledTaskTrigger -AtLogOn -User $env:USERNAME
$settings = New-ScheduledTaskSettingsSet -AllowStartIfOnBatteries -DontStopIfGoingOnBatteries `
            -ExecutionTimeLimit ([TimeSpan]::Zero)

Register-ScheduledTask -TaskName "MicroClimate Heartbeat" -Action $action -Trigger $trigger `
    -Settings $settings -Description "Sends a heartbeat to the MicroClimate ESP32 every 30 s" -Force | Out-Null
Start-ScheduledTask -TaskName "MicroClimate Heartbeat"