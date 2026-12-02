$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing

$size = 256
$bitmap = [System.Drawing.Bitmap]::new($size, $size, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
$graphics = [System.Drawing.Graphics]::FromImage($bitmap)
$graphics.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
$graphics.Clear([System.Drawing.Color]::Transparent)

function New-RoundedPath([float]$x, [float]$y, [float]$width, [float]$height, [float]$radius) {
    $path = [System.Drawing.Drawing2D.GraphicsPath]::new()
    $diameter = $radius * 2
    $path.AddArc($x, $y, $diameter, $diameter, 180, 90)
    $path.AddArc($x + $width - $diameter, $y, $diameter, $diameter, 270, 90)
    $path.AddArc($x + $width - $diameter, $y + $height - $diameter, $diameter, $diameter, 0, 90)
    $path.AddArc($x, $y + $height - $diameter, $diameter, $diameter, 90, 90)
    $path.CloseFigure()
    return $path
}

$background = New-RoundedPath 12 12 232 232 52
$gradient = [System.Drawing.Drawing2D.LinearGradientBrush]::new(
    [System.Drawing.PointF]::new(20, 20), [System.Drawing.PointF]::new(236, 236),
    [System.Drawing.Color]::FromArgb(255, 126, 92, 174), [System.Drawing.Color]::FromArgb(255, 229, 137, 166))
$graphics.FillPath($gradient, $background)

$cream = [System.Drawing.SolidBrush]::new([System.Drawing.Color]::FromArgb(255, 255, 249, 235))
$earLeft = [System.Drawing.PointF[]]@([System.Drawing.PointF]::new(55, 92),[System.Drawing.PointF]::new(69, 43),[System.Drawing.PointF]::new(111, 76))
$earRight = [System.Drawing.PointF[]]@([System.Drawing.PointF]::new(145, 76),[System.Drawing.PointF]::new(187, 43),[System.Drawing.PointF]::new(201, 92))
$graphics.FillPolygon($cream, $earLeft); $graphics.FillPolygon($cream, $earRight)
$graphics.FillEllipse($cream, 48, 68, 160, 139)

$ink = [System.Drawing.Pen]::new([System.Drawing.Color]::FromArgb(255, 68, 54, 78), 10)
$ink.StartCap = $ink.EndCap = [System.Drawing.Drawing2D.LineCap]::Round
$graphics.DrawArc($ink, 78, 112, 42, 32, 20, 140)
$graphics.DrawArc($ink, 136, 112, 42, 32, 20, 140)
$nose = [System.Drawing.SolidBrush]::new([System.Drawing.Color]::FromArgb(255, 213, 113, 145))
$graphics.FillEllipse($nose, 120, 146, 16, 12)
$codePen = [System.Drawing.Pen]::new([System.Drawing.Color]::FromArgb(235, 255, 255, 255), 9)
$codePen.StartCap = $codePen.EndCap = [System.Drawing.Drawing2D.LineCap]::Round
$graphics.DrawLines($codePen, [System.Drawing.PointF[]]@([System.Drawing.PointF]::new(83,214),[System.Drawing.PointF]::new(65,225),[System.Drawing.PointF]::new(83,236)))
$graphics.DrawLines($codePen, [System.Drawing.PointF[]]@([System.Drawing.PointF]::new(173,214),[System.Drawing.PointF]::new(191,225),[System.Drawing.PointF]::new(173,236)))
$graphics.DrawLine($codePen, 143, 209, 113, 241)

$icon = [System.Drawing.Icon]::FromHandle($bitmap.GetHicon())
$output = Join-Path $PSScriptRoot '..\\resources\\meow.ico'
$stream = [System.IO.File]::Open($output, [System.IO.FileMode]::Create)
$icon.Save($stream)
$stream.Dispose(); $icon.Dispose(); $codePen.Dispose(); $nose.Dispose(); $ink.Dispose(); $cream.Dispose(); $gradient.Dispose(); $background.Dispose(); $graphics.Dispose(); $bitmap.Dispose()
