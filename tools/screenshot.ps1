<#
.SYNOPSIS
  Holt einen Screenshot vom Mini-CPU-Board über USB-Serial und speichert ihn als PNG.

.DESCRIPTION
  Das Board zeichnet jedes Frame in einen Sprite. Auf den Befehl "S" schickt es
  den Sprite-Inhalt als Rohdaten (RGB565, High-Byte zuerst):
      #SCREENSHOT <breite> <hoehe> RGB565BE\n <breite*hoehe*2 Bytes> \n#END\n
  Damit sieht man exakt, was das Board rendert – auch ohne (funktionierendes) Display.

  Den seriellen Monitor vorher schließen, sonst ist der Port belegt.

.EXAMPLE
  .\tools\screenshot.ps1 -Port COM10
  .\tools\screenshot.ps1 -Port COM10 -Count 8 -IntervalMs 100 -Out shots\frame.png
  .\tools\screenshot.ps1 -Port COM10 -Before "TN" -Count 1   # Einzelschritt an, 1 Schritt weiter
#>
param(
  [string]$Port       = "",       # leer = angeschlossenes ESP32-Board automatisch suchen
  [string]$Out        = "screenshot.png",
  [int]   $Count      = 1,        # Anzahl Bilder (bei >1 wird _01, _02 ... angehängt)
  [int]   $IntervalMs = 0,        # Pause zwischen den Bildern
  [int]   $Scale      = 2,        # Vergrößerung (Nearest Neighbour, pixelgenau)
  [string]$Before     = ""        # Befehle, die vorher gesendet werden (z. B. "P" für Pause)
)

$ErrorActionPreference = "Stop"
Add-Type -AssemblyName System.Drawing
. (Join-Path $PSScriptRoot "board_common.ps1")
if (-not $Port) { $Port = Find-BoardPort }

Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @"
using System;
using System.IO;
using System.IO.Ports;
using System.Text;
using System.Drawing;
using System.Drawing.Imaging;
using System.Drawing.Drawing2D;

public static class MiniCpuShot {
    static readonly byte[] Marker = Encoding.ASCII.GetBytes("#SCREENSHOT ");

    // Liest Bytes, bis der Header gefunden und das komplette Bild empfangen wurde
    public static Bitmap Grab(SerialPort port, int timeoutMs) {
        port.DiscardInBuffer();
        port.Write("S");
        var buf = new MemoryStream();
        var tmp = new byte[8192];
        var deadline = DateTime.Now.AddMilliseconds(timeoutMs);
        int headerEnd = -1, w = 0, h = 0, start = -1;

        while (DateTime.Now < deadline) {
            int n = 0;
            try { n = port.Read(tmp, 0, tmp.Length); } catch (TimeoutException) { }
            if (n > 0) buf.Write(tmp, 0, n);
            byte[] data = buf.GetBuffer();
            int len = (int)buf.Length;

            if (start < 0) {
                start = IndexOf(data, len, Marker);
                if (start < 0) continue;
            }
            if (headerEnd < 0) {
                int nl = Array.IndexOf(data, (byte)'\n', start, len - start);
                if (nl < 0) continue;
                string[] parts = Encoding.ASCII.GetString(data, start, nl - start).Trim().Split(' ');
                w = int.Parse(parts[1]); h = int.Parse(parts[2]);
                headerEnd = nl + 1;
            }
            if (len - headerEnd >= w * h * 2) return ToBitmap(data, headerEnd, w, h);
        }
        throw new TimeoutException("Kein vollstaendiger Screenshot empfangen (Port richtig? Sketch laeuft?)");
    }

    static int IndexOf(byte[] data, int len, byte[] pat) {
        for (int i = 0; i + pat.Length <= len; i++) {
            int k = 0;
            while (k < pat.Length && data[i + k] == pat[k]) k++;
            if (k == pat.Length) return i;
        }
        return -1;
    }

    // RGB565 (High-Byte zuerst) -> 24-Bit-Bitmap
    static Bitmap ToBitmap(byte[] d, int off, int w, int h) {
        var bmp = new Bitmap(w, h, PixelFormat.Format24bppRgb);
        var bd = bmp.LockBits(new Rectangle(0, 0, w, h), ImageLockMode.WriteOnly, PixelFormat.Format24bppRgb);
        var row = new byte[bd.Stride];
        for (int y = 0; y < h; y++) {
            for (int x = 0; x < w; x++) {
                int i = off + (y * w + x) * 2;
                int c = (d[i] << 8) | d[i + 1];
                int r = (c >> 11) & 0x1F, g = (c >> 5) & 0x3F, b = c & 0x1F;
                row[x * 3 + 0] = (byte)((b << 3) | (b >> 2));
                row[x * 3 + 1] = (byte)((g << 2) | (g >> 4));
                row[x * 3 + 2] = (byte)((r << 3) | (r >> 2));
            }
            System.Runtime.InteropServices.Marshal.Copy(row, 0, bd.Scan0 + y * bd.Stride, bd.Stride);
        }
        bmp.UnlockBits(bd);
        return bmp;
    }

    public static Bitmap Scale(Bitmap src, int factor) {
        if (factor <= 1) return src;
        var dst = new Bitmap(src.Width * factor, src.Height * factor, PixelFormat.Format24bppRgb);
        using (var g = Graphics.FromImage(dst)) {
            g.InterpolationMode = InterpolationMode.NearestNeighbor;
            g.PixelOffsetMode = PixelOffsetMode.Half;
            g.DrawImage(src, 0, 0, dst.Width, dst.Height);
        }
        return dst;
    }
}
"@

# DTR an / RTS aus: so wird das Board beim Öffnen NICHT zurückgesetzt
$sp = New-Object System.IO.Ports.SerialPort $Port, 115200
$sp.DtrEnable   = $true
$sp.RtsEnable   = $false
$sp.ReadTimeout = 200
$sp.Open()
try {
  if ($Before) { $sp.Write($Before); Start-Sleep -Milliseconds 300 }

  $outFull = if ([System.IO.Path]::IsPathRooted($Out)) { $Out } else { Join-Path (Get-Location) $Out }
  $outFull = [System.IO.Path]::GetFullPath($outFull)
  $dir  = [System.IO.Path]::GetDirectoryName($outFull)
  $base = [System.IO.Path]::GetFileNameWithoutExtension($outFull)
  if (-not (Test-Path $dir)) { New-Item -ItemType Directory -Force $dir | Out-Null }

  for ($i = 1; $i -le $Count; $i++) {
    # Einzelne Übertragungen können abbrechen (USB-CDC verwirft Daten bei vollem Puffer)
    $bmp = $null
    for ($try = 1; $try -le 3 -and -not $bmp; $try++) {
      try { $bmp = [MiniCpuShot]::Grab($sp, 3000) }
      catch { if ($try -eq 3) { throw }; Write-Warning "Screenshot $i unvollständig, neuer Versuch" }
    }
    $big  = [MiniCpuShot]::Scale($bmp, $Scale)
    $file = if ($Count -gt 1) { Join-Path $dir ("{0}_{1:D2}.png" -f $base, $i) } else { $outFull }
    $big.Save($file, [System.Drawing.Imaging.ImageFormat]::Png)
    Write-Output $file
    if ($i -lt $Count -and $IntervalMs -gt 0) { Start-Sleep -Milliseconds $IntervalMs }
  }
} finally {
  $sp.Close()
}
