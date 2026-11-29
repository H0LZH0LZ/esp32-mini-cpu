<#
.SYNOPSIS
  Baut aus PNG-Screenshots ein animiertes GIF (ohne Zusatzpakete).

.DESCRIPTION
  Jedes Bild bekommt eine eigene Farbpalette. Die Screenshots vom Board haben
  meist höchstens 256 Farben, dann ist das GIF verlustfrei. Bei mehr Farben
  werden seltene Farben auf die nächstliegende der 256 häufigsten abgebildet.
  Die Anzeigedauer jedes Bildes ergibt sich aus den Zeitstempeln der Dateien
  (also dem echten Abstand der Aufnahmen), außer -DelayMs ist angegeben.

.EXAMPLE
  .\tools\screenshot.ps1 -Before "R" -Count 80 -Out shots\f.png
  .\tools\make_gif.ps1 -Frames shots\f_*.png -Out docs\mini_cpu.gif

  Flüssiger mit Zeitlupe (Serial "Z" = 4x langsamer), abgespielt in Echtzeit:
  .\tools\screenshot.ps1 -Before "RZ" -Count 160 -Out shots\f.png
  .\tools\make_gif.ps1 -Frames shots\f_*.png -Out docs\mini_cpu.gif -TimeScale 0.25
#>
param(
  [Parameter(Mandatory)] [string]$Frames,     # Platzhalter, z. B. shots\f_*.png
  [Parameter(Mandatory)] [string]$Out,
  [int]$DelayMs = 0,                          # 0 = aus Datei-Zeitstempeln
  [int]$MaxDelayMs = 1000,
  [double]$Scale = 1.0,                       # z. B. 0.5 halbiert (Screenshots sind 2x)
  [double]$TimeScale = 1.0                    # Zeitlupen-Aufnahme: 0.25 spielt 4x schneller ab
)
$ErrorActionPreference = "Stop"
Add-Type -AssemblyName System.Drawing

Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @"
using System;
using System.IO;
using System.Linq;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Imaging;

public static class GifWriter {
    // Pixel einer Bitmap als 0xRRGGBB
    static int[] Pixels(Bitmap bmp) {
        var r = new Rectangle(0, 0, bmp.Width, bmp.Height);
        var bd = bmp.LockBits(r, ImageLockMode.ReadOnly, PixelFormat.Format32bppArgb);
        var px = new int[bmp.Width * bmp.Height];
        System.Runtime.InteropServices.Marshal.Copy(bd.Scan0, px, 0, px.Length);
        bmp.UnlockBits(bd);
        for (int i = 0; i < px.Length; i++) px[i] &= 0xFFFFFF;
        return px;
    }

    // Palette (max. 256) + Index je Pixel
    static void Quantize(int[] px, out int[] palette, out byte[] idx) {
        var count = new Dictionary<int, int>();
        foreach (var c in px) { int n; count.TryGetValue(c, out n); count[c] = n + 1; }
        palette = count.OrderByDescending(kv => kv.Value).Take(256).Select(kv => kv.Key).ToArray();
        var map = new Dictionary<int, byte>();
        for (int i = 0; i < palette.Length; i++) map[palette[i]] = (byte)i;
        foreach (var c in count.Keys) {
            if (map.ContainsKey(c)) continue;
            int best = 0; long bestD = long.MaxValue;
            for (int i = 0; i < palette.Length; i++) {
                long dr = ((c >> 16) & 255) - ((palette[i] >> 16) & 255);
                long dg = ((c >> 8) & 255) - ((palette[i] >> 8) & 255);
                long db = (c & 255) - (palette[i] & 255);
                long d = dr * dr * 3 + dg * dg * 4 + db * db * 2;
                if (d < bestD) { bestD = d; best = i; }
            }
            map[c] = (byte)best;
        }
        idx = new byte[px.Length];
        for (int i = 0; i < px.Length; i++) idx[i] = map[px[i]];
    }

    // LZW-Kompression nach GIF-Spezifikation (Startcodegröße 8 Bit)
    static byte[] Lzw(byte[] data) {
        const int minCode = 8, clear = 256, eoi = 257;
        var output = new List<byte>();
        int bitBuf = 0, bitCnt = 0, codeSize = minCode + 1, next = eoi + 1;
        var dict = new Dictionary<int, int>();
        Action<int> emit = code => {
            bitBuf |= code << bitCnt; bitCnt += codeSize;
            while (bitCnt >= 8) { output.Add((byte)(bitBuf & 255)); bitBuf >>= 8; bitCnt -= 8; }
        };
        emit(clear);
        int prefix = data[0];
        for (int i = 1; i < data.Length; i++) {
            int k = data[i];
            int key = (prefix << 8) | k;
            int code;
            if (dict.TryGetValue(key, out code)) { prefix = code; continue; }
            emit(prefix);
            if (next < 4096) {
                dict[key] = next++;
                if (next > (1 << codeSize) && codeSize < 12) codeSize++;
            } else {
                emit(clear); dict.Clear(); codeSize = minCode + 1; next = eoi + 1;
            }
            prefix = k;
        }
        emit(prefix);
        emit(eoi);
        if (bitCnt > 0) output.Add((byte)(bitBuf & 255));
        return output.ToArray();
    }

    public static void Write(string path, string[] files, int[] delaysCs, double scale) {
        using (var fs = new FileStream(path, FileMode.Create))
        using (var w = new BinaryWriter(fs)) {
            int width = 0, height = 0;
            for (int f = 0; f < files.Length; f++) {
                using (var src = (Bitmap)Image.FromFile(files[f])) {
                    int fw = (int)Math.Round(src.Width * scale), fh = (int)Math.Round(src.Height * scale);
                    using (var bmp = new Bitmap(fw, fh, PixelFormat.Format32bppArgb)) {
                        using (var g = Graphics.FromImage(bmp)) {
                            g.InterpolationMode = System.Drawing.Drawing2D.InterpolationMode.NearestNeighbor;
                            g.PixelOffsetMode = System.Drawing.Drawing2D.PixelOffsetMode.Half;
                            g.DrawImage(src, 0, 0, fw, fh);
                        }
                        if (f == 0) {
                            width = fw; height = fh;
                            w.Write(System.Text.Encoding.ASCII.GetBytes("GIF89a"));
                            w.Write((ushort)width); w.Write((ushort)height);
                            w.Write((byte)0x00); w.Write((byte)0); w.Write((byte)0);   // keine globale Palette
                            // Endlosschleife (NETSCAPE2.0)
                            w.Write(new byte[] { 0x21, 0xFF, 0x0B });
                            w.Write(System.Text.Encoding.ASCII.GetBytes("NETSCAPE2.0"));
                            w.Write(new byte[] { 0x03, 0x01, 0x00, 0x00, 0x00 });
                        }
                        int[] pal; byte[] idx;
                        Quantize(Pixels(bmp), out pal, out idx);
                        // Graphic Control Extension: Anzeigedauer
                        w.Write(new byte[] { 0x21, 0xF9, 0x04, 0x04 });
                        w.Write((ushort)delaysCs[f]);
                        w.Write(new byte[] { 0x00, 0x00 });
                        // Image Descriptor mit lokaler Palette (256 Einträge)
                        w.Write((byte)0x2C); w.Write((ushort)0); w.Write((ushort)0);
                        w.Write((ushort)fw); w.Write((ushort)fh);
                        w.Write((byte)0x87);
                        for (int i = 0; i < 256; i++) {
                            int c = i < pal.Length ? pal[i] : 0;
                            w.Write((byte)((c >> 16) & 255)); w.Write((byte)((c >> 8) & 255)); w.Write((byte)(c & 255));
                        }
                        w.Write((byte)8);
                        byte[] lz = Lzw(idx);
                        for (int o = 0; o < lz.Length; o += 255) {
                            int n = Math.Min(255, lz.Length - o);
                            w.Write((byte)n); w.Write(lz, o, n);
                        }
                        w.Write((byte)0);
                    }
                }
            }
            w.Write((byte)0x3B);
        }
    }
}
"@

$files = @(Get-ChildItem $Frames | Sort-Object Name)
if ($files.Count -lt 2) { throw "Mindestens 2 Bilder nötig: $Frames" }
$delays = for ($i = 0; $i -lt $files.Count; $i++) {
  if ($DelayMs -gt 0) { $ms = $DelayMs }
  elseif ($i -lt $files.Count - 1) { $ms = ($files[$i + 1].LastWriteTime - $files[$i].LastWriteTime).TotalMilliseconds }
  else { $ms = ($files[$i].LastWriteTime - $files[$i - 1].LastWriteTime).TotalMilliseconds }
  if ($DelayMs -le 0) { $ms = $ms * $TimeScale }
  [int][math]::Max(2, [math]::Min($MaxDelayMs, $ms) / 10)   # GIF zählt in 1/100 s
}
$outPath = if ([System.IO.Path]::IsPathRooted($Out)) { $Out } else { Join-Path (Get-Location) $Out }
[GifWriter]::Write($outPath, [string[]]($files | ForEach-Object FullName), [int[]]$delays, $Scale)
$len = (Get-Item $outPath).Length
Write-Output ("{0}: {1} Bilder, {2:N0} KB, Ø {3} ms/Bild" -f $Out, $files.Count, ($len / 1KB), [int](($delays | Measure-Object -Average).Average * 10))
