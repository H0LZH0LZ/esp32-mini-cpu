<#
.SYNOPSIS
  Legt einen Frame aus dem Original-Reel neben einen Screenshot vom Board.

.DESCRIPTION
  Die Referenzbilder in docs/reference/ sind Raster aus 6x4 Frames (je 240x240).
  -Cell zählt zeilenweise von links oben ab 0.

.EXAMPLE
  .\tools\compare.ps1 -Reference docs\reference\original_frames_1.jpg -Cell 1 -Shot shot.png -Out cmp.png
#>
param(
  [Parameter(Mandatory)] [string]$Reference,
  [Parameter(Mandatory)] [int]   $Cell,
  [Parameter(Mandatory)] [string]$Shot,
  [Parameter(Mandatory)] [string]$Out,
  [int]$CellSize = 240,
  [int]$Columns  = 6,
  [int]$Height   = 344        # Zielhöhe beider Hälften
)
$ErrorActionPreference = "Stop"
Add-Type -AssemblyName System.Drawing

$refImg  = [System.Drawing.Image]::FromFile((Resolve-Path $Reference))
$shotImg = [System.Drawing.Image]::FromFile((Resolve-Path $Shot))
try {
  $src = New-Object System.Drawing.Rectangle (($Cell % $Columns) * $CellSize), ([math]::Floor($Cell / $Columns) * $CellSize), $CellSize, $CellSize
  $shotImgW = [int]($shotImg.Width * $Height / $shotImg.Height)
  $gap = 12
  $bmp = New-Object System.Drawing.Bitmap ($Height + $gap + $shotImgW), $Height
  $g = [System.Drawing.Graphics]::FromImage($bmp)
  $g.Clear([System.Drawing.Color]::FromArgb(40, 40, 40))
  $g.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
  $g.DrawImage($refImg, (New-Object System.Drawing.Rectangle 0, 0, $Height, $Height), $src, [System.Drawing.GraphicsUnit]::Pixel)
  $g.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::NearestNeighbor
  $g.DrawImage($shotImg, (New-Object System.Drawing.Rectangle ($Height + $gap), 0, $shotImgW, $Height))
  $g.Dispose()
  $outPath = if ([System.IO.Path]::IsPathRooted($Out)) { $Out } else { Join-Path (Get-Location) $Out }
  $bmp.Save($outPath, [System.Drawing.Imaging.ImageFormat]::Png)
  $bmp.Dispose()
  Write-Output $Out
} finally {
  $refImg.Dispose(); $shotImg.Dispose()
}
