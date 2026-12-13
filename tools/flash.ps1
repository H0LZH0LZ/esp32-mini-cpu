<#
.SYNOPSIS
  Kompiliert und flasht mini_cpu oder display_test – erkennt Port und Chip automatisch.

.DESCRIPTION
  1. Sucht das angeschlossene ESP32-Board (USB-VID 303A).
  2. Fragt per esptool ab, ob es ein ESP32-C6 oder ESP32-S3 ist.
  3. Kompiliert mit dem passenden Board (FQBN) und lädt hoch.
  Die Firmware selbst wählt die Pins über board.h anhand des Zielchips.

  Jeder Chip hat einen eigenen Build-Ordner im TEMP, damit sich die Builds
  nicht gegenseitig verdrängen (der erste Build je Chip dauert >10 min).

.EXAMPLE
  .\tools\flash.ps1                          # mini_cpu, alles automatisch
  .\tools\flash.ps1 -Sketch display_test
  .\tools\flash.ps1 -Chip esp32s3 -CompileOnly   # ohne Board, nur bauen
  .\tools\flash.ps1 -Chip tdisplays3           # LILYGO T-Display-S3 (nicht automatisch erkennbar)
  .\tools\flash.ps1 -Monitor 10              # danach 10 s Serial mitlesen
#>
param(
  [ValidateSet("mini_cpu", "display_test")]
  [string]$Sketch = "mini_cpu",
  [string]$Port   = "",                         # leer = automatisch
  [ValidateSet("", "esp32c6", "esp32s3", "tdisplays3")]
  [string]$Chip   = "",                         # leer = automatisch per esptool; T-Display-S3: tdisplays3
  [switch]$CompileOnly,
  [int]   $Monitor = 0                          # Sekunden Serial-Ausgabe nach dem Flashen
)
$ErrorActionPreference = "Stop"
. (Join-Path $PSScriptRoot "board_common.ps1")
$repo = Split-Path $PSScriptRoot -Parent
$cli  = Get-ArduinoCli

if (-not $CompileOnly -and -not $Port) { $Port = Find-BoardPort; Write-Host "Port:  $Port" }
if (-not $Chip) {
  if ($CompileOnly) { throw "Für -CompileOnly ohne Board bitte -Chip esp32c6, esp32s3 oder tdisplays3 angeben." }
  $Chip = Get-BoardChip $Port
  if ($Chip -eq "esp32s3") { Write-Host "Hinweis: ESP32-S3 erkannt -> Firmware für den Waveshare-S3. Für das LILYGO T-Display-S3: -Chip tdisplays3" }
}
$fqbn  = $script:BoardFqbn[$Chip]
$build = Join-Path $env:TEMP "build_${Sketch}_$Chip"
Write-Host "Chip:  $Chip"
Write-Host "FQBN:  $fqbn"

Write-Host "Kompiliere $Sketch ..."
$log = & $cli compile --fqbn $fqbn --build-path $build (Join-Path $repo $Sketch) 2>&1 | Out-String
if ($LASTEXITCODE -ne 0) {
  Write-Host ($log -split "`n" | Select-String "error" -Context 0,3 | Out-String)
  throw "Kompilieren fehlgeschlagen."
}
($log -split "`n" | Select-String "Sketch verwendet|Sketch uses|Globale Variablen|Global variables") | ForEach-Object { Write-Host $_.Line.Trim() }
if ($CompileOnly) { return }

Write-Host "Lade hoch auf $Port ..."
$up = & $cli upload --fqbn $fqbn -p $Port --input-dir $build (Join-Path $repo $Sketch) 2>&1 | Out-String
if ($LASTEXITCODE -ne 0) {
  Write-Host $up
  throw "Upload fehlgeschlagen. Bootmodus: BOOT gedrückt halten, Board neu einstecken, BOOT loslassen, dann erneut."
}
Write-Host "Fertig."

if ($Monitor -gt 0) {
  Start-Sleep -Milliseconds 1500
  # DTR an / RTS aus: Öffnen setzt das Board nicht zurück
  $sp = New-Object System.IO.Ports.SerialPort $Port, 115200
  $sp.DtrEnable = $true; $sp.RtsEnable = $false
  $sp.Open()
  try {
    $end = (Get-Date).AddSeconds($Monitor)
    while ((Get-Date) -lt $end) {
      $chunk = $sp.ReadExisting()
      if ($chunk) { Write-Host -NoNewline $chunk }
      Start-Sleep -Milliseconds 200
    }
  } finally { $sp.Close() }
}
