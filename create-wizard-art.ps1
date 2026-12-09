$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing

$root = $PSScriptRoot
$icoBytes = [System.IO.File]::ReadAllBytes((Join-Path $root 'RungoPad.ico'))
$frameCount = [BitConverter]::ToUInt16($icoBytes, 4)
$selectedFrame = -1
for ($i = 0; $i -lt $frameCount; $i++) {
    $entry = 6 + (16 * $i)
    $frameWidth = if ($icoBytes[$entry] -eq 0) { 256 } else { [int]$icoBytes[$entry] }
    $frameHeight = if ($icoBytes[$entry + 1] -eq 0) { 256 } else { [int]$icoBytes[$entry + 1] }
    if ($frameWidth -ge 256 -and $frameHeight -ge 256) { $selectedFrame = $entry; break }
}
if ($selectedFrame -lt 0) { throw 'No 256x256 frame was found in RungoPad.ico.' }
$frameSize = [BitConverter]::ToUInt32($icoBytes, $selectedFrame + 8)
$frameOffset = [BitConverter]::ToUInt32($icoBytes, $selectedFrame + 12)
$frameStream = [System.IO.MemoryStream]::new($icoBytes, [int]$frameOffset, [int]$frameSize, $false)
$frameImage = [System.Drawing.Image]::FromStream($frameStream)
$logo = [System.Drawing.Bitmap]::new($frameImage)
$frameImage.Dispose(); $frameStream.Dispose()

function New-PixelCanvas([int]$width, [int]$height) {
    $bitmap = [System.Drawing.Bitmap]::new($width, $height, [System.Drawing.Imaging.PixelFormat]::Format24bppRgb)
    $graphics = [System.Drawing.Graphics]::FromImage($bitmap)
    $graphics.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::None
    $graphics.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::NearestNeighbor
    $graphics.PixelOffsetMode = [System.Drawing.Drawing2D.PixelOffsetMode]::Half
    $graphics.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::SingleBitPerPixelGridFit
    return @{ Bitmap = $bitmap; Graphics = $graphics }
}

function Draw-RetroWindow($graphics, [int]$x, [int]$y, [int]$width, [int]$height) {
    $black = [System.Drawing.SolidBrush]::new([System.Drawing.Color]::FromArgb(0, 0, 0))
    $shadow = [System.Drawing.SolidBrush]::new([System.Drawing.Color]::FromArgb(7, 12, 25))
    $edge = [System.Drawing.SolidBrush]::new([System.Drawing.Color]::FromArgb(255, 255, 255))
    $mid = [System.Drawing.SolidBrush]::new([System.Drawing.Color]::FromArgb(128, 128, 128))
    $body = [System.Drawing.SolidBrush]::new([System.Drawing.Color]::FromArgb(192, 192, 192))
    $title = [System.Drawing.SolidBrush]::new([System.Drawing.Color]::FromArgb(0, 0, 128))
    $graphics.FillRectangle($shadow, $x + 3, $y + 3, $width, $height)
    $graphics.FillRectangle($black, $x, $y, $width, $height)
    $graphics.FillRectangle($edge, $x + 1, $y + 1, $width - 2, $height - 2)
    $graphics.FillRectangle($mid, $x + 2, $y + 2, $width - 4, $height - 4)
    $graphics.FillRectangle($body, $x + 3, $y + 3, $width - 6, $height - 6)
    $graphics.FillRectangle($title, $x + 4, $y + 4, $width - 8, 13)
    $black.Dispose(); $shadow.Dispose(); $edge.Dispose(); $mid.Dispose(); $body.Dispose(); $title.Dispose()
}

function Save-NearestBmp($sourceBitmap, [int]$scale, [string]$path) {
    $output = [System.Drawing.Bitmap]::new(
        $sourceBitmap.Width * $scale,
        $sourceBitmap.Height * $scale,
        [System.Drawing.Imaging.PixelFormat]::Format24bppRgb)
    $graphics = [System.Drawing.Graphics]::FromImage($output)
    $graphics.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::None
    $graphics.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::NearestNeighbor
    $graphics.PixelOffsetMode = [System.Drawing.Drawing2D.PixelOffsetMode]::Half
    $graphics.DrawImage($sourceBitmap, [System.Drawing.Rectangle]::new(0, 0, $output.Width, $output.Height))
    $output.Save($path, [System.Drawing.Imaging.ImageFormat]::Bmp)
    $graphics.Dispose(); $output.Dispose()
}

# 164x314 artwork is enlarged 5x with nearest-neighbor pixels for Inno Setup's 164:314 panel.
$large = New-PixelCanvas 164 314
$g = $large.Graphics
$navy = [System.Drawing.SolidBrush]::new([System.Drawing.Color]::FromArgb(24, 39, 70))
$dark = [System.Drawing.SolidBrush]::new([System.Drawing.Color]::FromArgb(12, 22, 42))
$teal = [System.Drawing.SolidBrush]::new([System.Drawing.Color]::FromArgb(35, 91, 100))
$cream = [System.Drawing.SolidBrush]::new([System.Drawing.Color]::FromArgb(232, 218, 181))
$gold = [System.Drawing.SolidBrush]::new([System.Drawing.Color]::FromArgb(207, 159, 72))
$white = [System.Drawing.SolidBrush]::new([System.Drawing.Color]::FromArgb(244, 238, 214))
$mid = [System.Drawing.SolidBrush]::new([System.Drawing.Color]::FromArgb(128, 128, 128))
$g.FillRectangle($navy, 0, 0, 164, 314)

# Sparse square pixels decorate the flat background; no gradients or rounded shapes.
for ($row = 0; $row -lt 10; $row++) {
    for ($column = 0; $column -lt 3; $column++) {
        if ((($row + $column) % 3) -eq 0) {
            $g.FillRectangle($teal, 8 + (8 * $column), 52 + (8 * $row), 3, 3)
        }
    }
}
$g.FillRectangle($gold, 16, 16, 8, 2)
$g.FillRectangle($gold, 26, 16, 2, 2)
$brandFont = [System.Drawing.Font]::new('Consolas', 11, [System.Drawing.FontStyle]::Bold, [System.Drawing.GraphicsUnit]::Pixel)
$g.DrawString('RungoPad', $brandFont, $white, 16, 22)
$brandFont.Dispose()
$g.FillRectangle($gold, 16, 40, 42, 2)

# Hard-edged logo tile and visibly pixelated version of the supplied book mark.
$g.FillRectangle($dark, 53, 60, 59, 59)
$g.FillRectangle($gold, 51, 58, 59, 2)
$g.FillRectangle($gold, 51, 117, 59, 2)
$g.FillRectangle($gold, 51, 58, 2, 61)
$g.FillRectangle($gold, 108, 58, 2, 61)
$g.DrawImage($logo, [System.Drawing.Rectangle]::new(57, 64, 47, 47))

# Squared retro editor window with a blue title strip and chunky syntax bars.
Draw-RetroWindow $g 14 139 136 143
$titleWhite = [System.Drawing.SolidBrush]::new([System.Drawing.Color]::FromArgb(255, 255, 255))
$tinyFont = [System.Drawing.Font]::new('Consolas', 6, [System.Drawing.FontStyle]::Bold, [System.Drawing.GraphicsUnit]::Pixel)
$g.DrawString('RungoPad', $tinyFont, $titleWhite, 20, 142)
$tinyFont.Dispose(); $titleWhite.Dispose()
$g.FillRectangle($white, 135, 143, 10, 10)
$black = [System.Drawing.SolidBrush]::new([System.Drawing.Color]::FromArgb(0, 0, 0))
$g.FillRectangle($black, 137, 145, 2, 2)
$g.FillRectangle($black, 141, 145, 2, 2)
$g.FillRectangle($black, 139, 147, 2, 2)
$g.FillRectangle($black, 137, 149, 2, 2)
$g.FillRectangle($black, 141, 149, 2, 2)
$black.Dispose()
$g.FillRectangle($white, 19, 158, 126, 110)

$lineColors = @(
    [System.Drawing.SolidBrush]::new([System.Drawing.Color]::FromArgb(0, 0, 128)),
    [System.Drawing.SolidBrush]::new([System.Drawing.Color]::FromArgb(0, 96, 80)),
    [System.Drawing.SolidBrush]::new([System.Drawing.Color]::FromArgb(128, 64, 0)),
    [System.Drawing.SolidBrush]::new([System.Drawing.Color]::FromArgb(96, 32, 112)))
$rows = @(@(34, 18, 37), @(34, 29, 24), @(34, 40, 49), @(34, 51, 31), @(34, 62, 43), @(34, 73, 21), @(34, 84, 54), @(34, 95, 35))
for ($i = 0; $i -lt $rows.Count; $i++) {
    $row = $rows[$i]
    $lineBrush = $lineColors[$i % $lineColors.Count]
    $g.FillRectangle($lineBrush, $row[0], 164 + $row[1], $row[2], 3)
    $g.FillRectangle($teal, 24, 164 + $row[1], 2, 3)
}
foreach ($brush in $lineColors) { $brush.Dispose() }
$g.FillRectangle($gold, 26, 252, 4, 4)
$g.FillRectangle($teal, 35, 252, 46, 2)

# Status strip and stepped accent blocks at the base.
$g.FillRectangle($mid, 19, 271, 126, 6)
$g.FillRectangle($dark, 0, 296, 164, 18)
$g.FillRectangle($gold, 16, 300, 24, 3)
$g.FillRectangle($teal, 44, 300, 12, 3)
$g.FillRectangle($cream, 60, 300, 48, 3)
$g.Dispose()

$small = New-PixelCanvas 64 64
$sg = $small.Graphics
$smallBg = [System.Drawing.SolidBrush]::new([System.Drawing.Color]::FromArgb(24, 39, 70))
$smallEdge = [System.Drawing.SolidBrush]::new([System.Drawing.Color]::FromArgb(207, 159, 72))
$sg.FillRectangle($smallBg, 0, 0, 64, 64)
$sg.FillRectangle($smallEdge, 3, 3, 58, 2)
$sg.FillRectangle($smallEdge, 3, 59, 58, 2)
$sg.FillRectangle($smallEdge, 3, 3, 2, 58)
$sg.FillRectangle($smallEdge, 59, 3, 2, 58)
$sg.FillRectangle($dark, 10, 10, 44, 44)
$sg.DrawImage($logo, [System.Drawing.Rectangle]::new(13, 13, 38, 38))
Save-NearestBmp $large.Bitmap 5 (Join-Path $root 'RungoPadWizard.bmp')
Save-NearestBmp $small.Bitmap 4 (Join-Path $root 'RungoPadWizardSmall.bmp')
$smallBg.Dispose(); $smallEdge.Dispose(); $dark.Dispose(); $sg.Dispose()
$small.Bitmap.Dispose(); $large.Bitmap.Dispose(); $logo.Dispose()
$navy.Dispose(); $dark.Dispose(); $teal.Dispose(); $cream.Dispose(); $gold.Dispose(); $white.Dispose(); $mid.Dispose()
