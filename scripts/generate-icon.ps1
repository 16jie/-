<#
.SYNOPSIS
    生成 "选择困难症患者福音战士" 的多尺寸应用图标。

.DESCRIPTION
    只依赖 Windows 自带的 .NET System.Drawing，不需要 ImageMagick 等外部工具。
    图标是紫色圆角方块上的一枚白色骰子，中心骰点使用霓虹绿，呼应标题区的配色。

.EXAMPLE
    pwsh -NoProfile -ExecutionPolicy Bypass -File scripts/generate-icon.ps1
#>
[CmdletBinding()]
param(
    [string]$Output = (Join-Path $PSScriptRoot '..\assets\app.ico'),
    [string]$Preview = ''
)

$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing

function New-RoundedRectanglePath {
    param(
        [single]$X,
        [single]$Y,
        [single]$Width,
        [single]$Height,
        [single]$Radius
    )

    $diameter = $Radius * 2
    $path = [System.Drawing.Drawing2D.GraphicsPath]::new()
    [void]$path.AddArc($X, $Y, $diameter, $diameter, 180, 90)
    [void]$path.AddArc($X + $Width - $diameter, $Y, $diameter, $diameter, 270, 90)
    [void]$path.AddArc($X + $Width - $diameter, $Y + $Height - $diameter, $diameter, $diameter, 0, 90)
    [void]$path.AddArc($X, $Y + $Height - $diameter, $diameter, $diameter, 90, 90)
    [void]$path.CloseFigure()
    return $path
}

function New-IconPngBytes {
    param([int]$Size)

    $bitmap = [System.Drawing.Bitmap]::new($Size, $Size, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $graphics = [System.Drawing.Graphics]::FromImage($bitmap)
    $backgroundPath = $null
    $backgroundBrush = $null
    $shadowPath = $null
    $shadowBrush = $null
    $diePath = $null
    $dieBrush = $null
    $pipBrush = $null
    $accentBrush = $null
    $stream = $null

    try {
        $graphics.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
        $graphics.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
        $graphics.PixelOffsetMode = [System.Drawing.Drawing2D.PixelOffsetMode]::HighQuality
        $graphics.CompositingQuality = [System.Drawing.Drawing2D.CompositingQuality]::HighQuality
        $graphics.Clear([System.Drawing.Color]::Transparent)

        # 紫色渐变圆角底板。
        $inset = [single]($Size * 0.055)
        $boardSide = [single]($Size - ($inset * 2))
        $boardRadius = [single]($Size * 0.22)
        $backgroundPath = New-RoundedRectanglePath -X $inset -Y $inset -Width $boardSide -Height $boardSide -Radius $boardRadius
        $backgroundBrush = [System.Drawing.Drawing2D.LinearGradientBrush]::new(
            [System.Drawing.RectangleF]::new($inset, $inset, $boardSide, $boardSide),
            [System.Drawing.Color]::FromArgb(110, 76, 201),
            [System.Drawing.Color]::FromArgb(58, 39, 112),
            [single]65)
        $graphics.FillPath($backgroundBrush, $backgroundPath)

        # 骰子略微顺时针倾斜，带一层半透明阴影。
        $center = [single]($Size / 2.0)
        $dieSize = [single]($Size * 0.56)
        $half = [single]($dieSize / 2.0)
        $dieRadius = [single]($dieSize * 0.21)
        $graphics.TranslateTransform($center, $center)
        $graphics.RotateTransform(10)

        $shadowOffsetX = [single]($Size * 0.012)
        $shadowOffsetY = [single]($Size * 0.02)
        $shadowPath = New-RoundedRectanglePath -X (-$half + $shadowOffsetX) -Y (-$half + $shadowOffsetY) -Width $dieSize -Height $dieSize -Radius $dieRadius
        $shadowBrush = [System.Drawing.SolidBrush]::new([System.Drawing.Color]::FromArgb(70, 15, 9, 35))
        $graphics.FillPath($shadowBrush, $shadowPath)

        $diePath = New-RoundedRectanglePath -X (-$half) -Y (-$half) -Width $dieSize -Height $dieSize -Radius $dieRadius
        $dieBrush = [System.Drawing.SolidBrush]::new([System.Drawing.Color]::White)
        $graphics.FillPath($dieBrush, $diePath)

        # 三个骰点：左上、中心、右下；中心使用霓虹绿。
        $offset = [single]($Size * 0.14)
        $pipRadius = [single]($Size * 0.055)
        $pipDiameter = [single]($pipRadius * 2)
        $pipBrush = [System.Drawing.SolidBrush]::new([System.Drawing.Color]::FromArgb(91, 61, 175))
        $accentBrush = [System.Drawing.SolidBrush]::new([System.Drawing.Color]::FromArgb(124, 255, 107))

        $graphics.FillEllipse($pipBrush, [single](-$offset - $pipRadius), [single](-$offset - $pipRadius), $pipDiameter, $pipDiameter)
        $graphics.FillEllipse($accentBrush, [single](-$pipRadius), [single](-$pipRadius), $pipDiameter, $pipDiameter)
        $graphics.FillEllipse($pipBrush, [single]($offset - $pipRadius), [single]($offset - $pipRadius), $pipDiameter, $pipDiameter)

        $stream = [System.IO.MemoryStream]::new()
        $bitmap.Save($stream, [System.Drawing.Imaging.ImageFormat]::Png)
        [byte[]]$pngBytes = $stream.ToArray()
        return ,$pngBytes
    } finally {
        if ($null -ne $stream) { $stream.Dispose() }
        if ($null -ne $accentBrush) { $accentBrush.Dispose() }
        if ($null -ne $pipBrush) { $pipBrush.Dispose() }
        if ($null -ne $dieBrush) { $dieBrush.Dispose() }
        if ($null -ne $diePath) { $diePath.Dispose() }
        if ($null -ne $shadowBrush) { $shadowBrush.Dispose() }
        if ($null -ne $shadowPath) { $shadowPath.Dispose() }
        if ($null -ne $backgroundBrush) { $backgroundBrush.Dispose() }
        if ($null -ne $backgroundPath) { $backgroundPath.Dispose() }
        $graphics.Dispose()
        $bitmap.Dispose()
    }
}

$outputPath = [System.IO.Path]::GetFullPath($Output)
$outputDirectory = [System.IO.Path]::GetDirectoryName($outputPath)
if (-not (Test-Path -LiteralPath $outputDirectory)) {
    New-Item -ItemType Directory -Force -Path $outputDirectory | Out-Null
}

$sizes = @(16, 20, 24, 32, 40, 48, 64, 128, 256)
$images = @()
foreach ($size in $sizes) {
    $images += [pscustomobject]@{
        Size  = $size
        Bytes = [byte[]](New-IconPngBytes -Size $size)
    }
}

# ICO 文件：6 字节文件头 + 每个图像 16 字节目录项 + 图像数据。
$fileStream = [System.IO.File]::Open($outputPath, [System.IO.FileMode]::Create)
$writer = [System.IO.BinaryWriter]::new($fileStream)
try {
    $writer.Write([uint16]0)
    $writer.Write([uint16]1)
    $writer.Write([uint16]$images.Count)

    $offset = 6 + (16 * $images.Count)
    foreach ($image in $images) {
        $dimension = if ($image.Size -ge 256) { [byte]0 } else { [byte]$image.Size }
        $writer.Write($dimension)
        $writer.Write($dimension)
        $writer.Write([byte]0)
        $writer.Write([byte]0)
        $writer.Write([uint16]1)
        $writer.Write([uint16]32)
        $writer.Write([uint32]$image.Bytes.Length)
        $writer.Write([uint32]$offset)
        $offset += $image.Bytes.Length
    }
    foreach ($image in $images) {
        $writer.Write([byte[]]$image.Bytes)
    }
} finally {
    $writer.Dispose()
    $fileStream.Dispose()
}

Write-Host "Generated $outputPath ($($images.Count) sizes)"

if ($Preview -ne '') {
    $previewPath = [System.IO.Path]::GetFullPath($Preview)
    $previewDirectory = [System.IO.Path]::GetDirectoryName($previewPath)
    if (-not (Test-Path -LiteralPath $previewDirectory)) {
        New-Item -ItemType Directory -Force -Path $previewDirectory | Out-Null
    }
    $largest = $images | Where-Object { $_.Size -eq 256 } | Select-Object -First 1
    [System.IO.File]::WriteAllBytes($previewPath, [byte[]]$largest.Bytes)
    Write-Host "Generated preview $previewPath"
}
