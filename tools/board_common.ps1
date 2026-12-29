# Gemeinsame Hilfsfunktionen für die Tools (wird per Dot-Sourcing geladen).
#
# Unterstützte Boards – die Firmware wählt ihre Pins selbst anhand des Arduino-Boards
# (siehe board.h), hier wird nur das passende Arduino-Board (FQBN) gewählt.
# esptool erkennt nur den Chip: Ein ESP32-S3 gilt als Waveshare-S3-LCD-1.47, ein ESP32-C6 als
# Waveshare-C6-LCD-1.47. Für Boards mit gleichem Chip beim Flashen -Chip angeben:
# tdisplays3 (LILYGO T-Display-S3), esp32s3b (S3-LCD-1.47B), esp32s3touch, esp32c6touch.

$script:BoardFqbn = @{
  # Waveshare ESP32-C6-LCD-1.47
  "esp32c6" = "esp32:esp32:esp32c6:CDCOnBoot=cdc,PartitionScheme=huge_app"
  # Waveshare ESP32-S3-LCD-1.47: ESP32-S3R8, 16 MB Flash, 8 MB Octal-PSRAM
  "esp32s3" = "esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB"
  # LILYGO T-Display-S3: ESP32-S3R8, 16 MB Flash, 8 MB Octal-PSRAM, Display am Parallelbus
  "tdisplays3" = "esp32:esp32:lilygo_t_display_s3:USBMode=hwcdc,CDCOnBoot=cdc,PartitionScheme=app3M_fat9M_16MB"
  # Waveshare ESP32-C3-LCD-1.47 und ESP32-C5-LCD-1.47: 4 MB Flash
  "esp32c3" = "esp32:esp32:esp32c3:CDCOnBoot=cdc,PartitionScheme=huge_app"
  "esp32c5" = "esp32:esp32:esp32c5:CDCOnBoot=cdc,PartitionScheme=huge_app"
  # Varianten mit gleichem Chip, unterschieden über $script:BoardFlags
  "esp32s3b"     = "esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB"
  "esp32s3touch" = "esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB"
  "esp32c6touch" = "esp32:esp32:esp32c6:CDCOnBoot=cdc,PartitionScheme=huge_app"
}

# Zusätzliche Compiler-Schalter je Board (siehe board.h)
$script:BoardFlags = @{
  "esp32s3b"     = "-DWAVESHARE_S3_LCD_147B"
  "esp32s3touch" = "-DWAVESHARE_S3_TOUCH_LCD_147"
  "esp32c6touch" = "-DWAVESHARE_C6_TOUCH_LCD_147"
}

function Get-ArduinoCli {
  $c = Get-Command arduino-cli -ErrorAction SilentlyContinue
  if ($c) { return $c.Source }
  $p = Join-Path $env:LOCALAPPDATA "Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe"
  if (Test-Path $p) { return $p }
  throw "arduino-cli nicht gefunden (Arduino IDE installiert?)"
}

function Get-Esptool {
  $root = Join-Path $env:LOCALAPPDATA "Arduino15\packages\esp32\tools\esptool_py"
  $e = Get-ChildItem $root -Recurse -Filter esptool.exe -ErrorAction SilentlyContinue |
       Sort-Object FullName -Descending | Select-Object -First 1
  if (-not $e) { throw "esptool.exe nicht gefunden (ESP32-Core installiert?)" }
  return $e.FullName
}

# Sucht den seriellen Port eines angeschlossenen Espressif-Boards (USB-VID 303A).
function Find-BoardPort {
  $ports = @(Get-PnpDevice -PresentOnly -Class Ports -ErrorAction SilentlyContinue |
    Where-Object { $_.InstanceId -like "USB\VID_303A*" -and $_.FriendlyName -match "\((COM\d+)\)" } |
    ForEach-Object { [regex]::Match($_.FriendlyName, "\((COM\d+)\)").Groups[1].Value })
  if ($ports.Count -eq 0) {
    throw "Kein ESP32-Board gefunden. Board einstecken; falls es nicht erscheint: BOOT gedrückt halten, einstecken, BOOT loslassen."
  }
  if ($ports.Count -gt 1) {
    throw "Mehrere ESP32-Boards gefunden ($($ports -join ', ')). Bitte -Port angeben."
  }
  return $ports[0]
}

# Fragt per esptool den Chip ab: liefert "esp32c6", "esp32s3", "esp32c3" oder "esp32c5".
# Achtung: esptool setzt das Board dabei zurück.
function Get-BoardChip([string]$Port) {
  # "chip-id" ab esptool v5, "chip_id" davor (v5 akzeptiert beides mit Warnung)
  $out = & (Get-Esptool) --port $Port chip_id 2>&1 | Out-String
  # v4: "Chip is ESP32-C6 (...)"   v5: "Detecting chip type... ESP32-C6"
  $m = [regex]::Match($out, "(?:Chip is|Detecting chip type\.\.\.)\s+(ESP32-[A-Z0-9]+)")
  if (-not $m.Success) { throw "Chip an $Port nicht erkannt:`n$out" }
  $chip = $m.Groups[1].Value.ToLower().Replace("-", "")
  if (-not $script:BoardFqbn.ContainsKey($chip)) {
    throw "Chip $($m.Groups[1].Value) wird nicht unterstützt (nur ESP32-S3, -C3, -C5 und -C6)."
  }
  return $chip
}
