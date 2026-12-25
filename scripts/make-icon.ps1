# Generates resources\lightsuite.ico: rounded blue-to-teal tile with a white
# 2x2 grid of rounded tiles (the Light suite hub). Multi-size PNG-compressed ICO.
param(
    [string]$OutPath = (Join-Path $PSScriptRoot '..\resources\lightsuite.ico')
)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing

function New-IconBitmap([int]$size) {
    $bmp = New-Object System.Drawing.Bitmap($size, $size, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
    $g.PixelOffsetMode = [System.Drawing.Drawing2D.PixelOffsetMode]::HighQuality
    $g.Clear([System.Drawing.Color]::Transparent)

    $pad = [float]($size * 0.06)
    $rect = New-Object System.Drawing.RectangleF($pad, $pad, [float]($size - 2 * $pad), [float]($size - 2 * $pad))
    $radius = [float]($size * 0.22)
    $path = New-Object System.Drawing.Drawing2D.GraphicsPath
    $d = $radius * 2
    $path.AddArc($rect.X, $rect.Y, $d, $d, 180, 90)
    $path.AddArc($rect.Right - $d, $rect.Y, $d, $d, 270, 90)
    $path.AddArc($rect.Right - $d, $rect.Bottom - $d, $d, $d, 0, 90)
    $path.AddArc($rect.X, $rect.Bottom - $d, $d, $d, 90, 90)
    $path.CloseFigure()

    $c1 = [System.Drawing.Color]::FromArgb(255, 18, 108, 214)
    $c2 = [System.Drawing.Color]::FromArgb(255, 0, 168, 170)
    $brush = New-Object System.Drawing.Drawing2D.LinearGradientBrush($rect, $c1, $c2, [float]45)
    $g.FillPath($brush, $path)

    # Four rounded tiles (2x2) with slightly varied opacity.
    $tile = [float]($size * 0.215)
    $gap = [float]($size * 0.055)
    $start = [float](($size - (2 * $tile + $gap)) / 2)
    $r = [float]($size * 0.058)
    $alphas = @(255, 225, 225, 175)
    $index = 0
    for ($row = 0; $row -lt 2; $row++) {
        for ($col = 0; $col -lt 2; $col++) {
            $x = $start + $col * ($tile + $gap)
            $y = $start + $row * ($tile + $gap)
            $tilePath = New-Object System.Drawing.Drawing2D.GraphicsPath
            $td = $r * 2
            $tilePath.AddArc($x, $y, $td, $td, 180, 90)
            $tilePath.AddArc($x + $tile - $td, $y, $td, $td, 270, 90)
            $tilePath.AddArc($x + $tile - $td, $y + $tile - $td, $td, $td, 0, 90)
            $tilePath.AddArc($x, $y + $tile - $td, $td, $td, 90, 90)
            $tilePath.CloseFigure()
            $tb = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb($alphas[$index], 255, 255, 255))
            $g.FillPath($tb, $tilePath)
            $tb.Dispose(); $tilePath.Dispose()
            $index++
        }
    }

    $brush.Dispose(); $path.Dispose(); $g.Dispose()
    return $bmp
}

$sizes = @(16, 20, 24, 32, 40, 48, 64, 128, 256)
$pngs = @()
foreach ($s in $sizes) {
    $bmp = New-IconBitmap $s
    $ms = New-Object System.IO.MemoryStream
    $bmp.Save($ms, [System.Drawing.Imaging.ImageFormat]::Png)
    $pngs += ,$ms.ToArray()
    $bmp.Dispose(); $ms.Dispose()
}

$outDir = Split-Path -Parent $OutPath
if (-not (Test-Path $outDir)) { New-Item -ItemType Directory -Force -Path $outDir | Out-Null }
$fs = [System.IO.File]::Create($OutPath)
$bw = New-Object System.IO.BinaryWriter($fs)
$bw.Write([uint16]0); $bw.Write([uint16]1); $bw.Write([uint16]$sizes.Count)
$offset = 6 + 16 * $sizes.Count
for ($i = 0; $i -lt $sizes.Count; $i++) {
    $s = $sizes[$i]
    $bw.Write([byte]$(if ($s -ge 256) { 0 } else { $s }))
    $bw.Write([byte]$(if ($s -ge 256) { 0 } else { $s }))
    $bw.Write([byte]0); $bw.Write([byte]0)
    $bw.Write([uint16]1); $bw.Write([uint16]32)
    $bw.Write([uint32]$pngs[$i].Length)
    $bw.Write([uint32]$offset)
    $offset += $pngs[$i].Length
}
foreach ($png in $pngs) { $bw.Write($png) }
$bw.Dispose(); $fs.Dispose()
Write-Host "wrote $OutPath ($((Get-Item $OutPath).Length) bytes)"
