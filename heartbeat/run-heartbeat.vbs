Set shell = CreateObject("WScript.Shell")
shell.Run "powershell.exe -NoProfile -WindowStyle Hidden -ExecutionPolicy Bypass -File ""C:\GitHub\MicroClimate\heartbeat\heartbeat.ps1""", 0, False
