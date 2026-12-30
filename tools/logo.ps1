# Draws the Bandoneon Studio logo: a pear-yellow tile with a small bandoneon on it, two ink
# end boxes with button dots (blue for opening, coral for closing) and the bellows folds in
# between. Writes assets\logo.png (512 px) and assets\bandoneon-studio.ico (16 to 256 px).
param([string]$Out = (Join-Path $PSScriptRoot '..\assets'))
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
New-Item -ItemType Directory -Force $Out | Out-Null

function New-RoundRect([float]$x, [float]$y, [float]$w, [float]$h, [float]$r) {
    $p = New-Object System.Drawing.Drawing2D.GraphicsPath
    $d = $r * 2
    $p.AddArc($x, $y, $d, $d, 180, 90)
    $p.AddArc($x + $w - $d, $y, $d, $d, 270, 90)
    $p.AddArc($x + $w - $d, $y + $h - $d, $d, $d, 0, 90)
    $p.AddArc($x, $y + $h - $d, $d, $d, 90, 90)
    $p.CloseFigure()
    $p
}

function Get-Logo([int]$size) {
    $bmp = New-Object System.Drawing.Bitmap $size, $size, ([System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.SmoothingMode = 'AntiAlias'
    $g.PixelOffsetMode = 'HighQuality'
    $g.Clear([System.Drawing.Color]::Transparent)
    $s = [float]$size
    $small = $size -le 24
    $ink = [System.Drawing.Color]::FromArgb(255, 18, 22, 28)

    # Tile: pear yellow, a little lighter at the top.
    $m = $s * 0.03
    $tile = New-RoundRect $m $m ($s - 2 * $m) ($s - 2 * $m) ($s * 0.22)
    $bg = New-Object System.Drawing.Drawing2D.LinearGradientBrush (New-Object System.Drawing.PointF 0, 0), (New-Object System.Drawing.PointF 0, $s), ([System.Drawing.Color]::FromArgb(255, 252, 224, 72)), ([System.Drawing.Color]::FromArgb(255, 240, 196, 16))
    $g.FillPath($bg, $tile)

    # The two end boxes.
    $bw = $s * 0.2; $bh = $s * 0.46; $by = $s * 0.27
    $lx = $s * 0.12; $rx = $s - $s * 0.12 - $bw
    $box = New-Object System.Drawing.SolidBrush $ink
    $g.FillPath($box, (New-RoundRect $lx $by $bw $bh ($s * 0.05)))
    $g.FillPath($box, (New-RoundRect $rx $by $bw $bh ($s * 0.05)))

    # The bellows: a zigzag of folds between the boxes.
    $pw = [Math]::Max(1.2, $s * 0.03)
    $pen = New-Object System.Drawing.Pen $ink, $pw
    $pen.LineJoin = 'Round'
    $x0 = $lx + $bw; $x1 = $rx
    $folds = if ($small) { 2 } else { 4 }
    foreach ($edge in @(0, 1)) {
        $yA = if ($edge -eq 0) { $by + $s * 0.03 } else { $by + $bh - $s * 0.03 }
        $dy = if ($edge -eq 0) { -$s * 0.05 } else { $s * 0.05 }
        $pts = New-Object 'System.Collections.Generic.List[System.Drawing.PointF]'
        for ($i = 0; $i -le $folds * 2; $i++) {
            $x = $x0 + ($x1 - $x0) * $i / ($folds * 2)
            $y = if ($i % 2 -eq 0) { $yA } else { $yA + $dy }
            $pts.Add((New-Object System.Drawing.PointF $x, $y))
        }
        $g.DrawLines($pen, $pts.ToArray())
    }
    for ($i = 1; $i -lt $folds * 2; $i += 2) {
        $x = $x0 + ($x1 - $x0) * $i / ($folds * 2)
        $g.DrawLine($pen, $x, $by - $s * 0.02, $x, $by + $bh + $s * 0.02)
    }

    # Buttons: blue dots on the left box, coral on the right.
    if (-not $small) {
        $blue = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(255, 80, 160, 240))
        $coral = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(255, 240, 110, 104))
        $r = $s * 0.03
        foreach ($row in 0..2) {
            foreach ($col in 0..1) {
                $cx = $bw * (0.32 + 0.36 * $col); $cy = $by + $bh * (0.25 + 0.25 * $row) + ($col * $s * 0.03)
                $g.FillEllipse($blue, $lx + $cx - $r, $cy - $r, 2 * $r, 2 * $r)
                $g.FillEllipse($coral, $rx + $cx - $r, $cy - $r, 2 * $r, 2 * $r)
            }
        }
    }
    $rim = New-Object System.Drawing.Pen ([System.Drawing.Color]::FromArgb(60, 18, 22, 28)), ([Math]::Max(1.0, $s * 0.01))
    $g.DrawPath($rim, $tile)
    $g.Dispose()
    $bmp
}

$logo = Get-Logo 512
$logo.Save((Join-Path $Out 'logo.png'), [System.Drawing.Imaging.ImageFormat]::Png)
$logo.Dispose()

# ICO: header, one directory entry per size, then each image: 32-bit DIB below 256 px (what
# every Windows component reads), PNG at 256 px.
function Get-Dib([System.Drawing.Bitmap]$b) {
    $z = $b.Width
    $ms = New-Object System.IO.MemoryStream
    $w = New-Object System.IO.BinaryWriter $ms
    $w.Write([uint32]40); $w.Write([int32]$z); $w.Write([int32]($z * 2)); $w.Write([uint16]1); $w.Write([uint16]32)
    $w.Write([uint32]0); $w.Write([uint32]0); $w.Write([int32]0); $w.Write([int32]0); $w.Write([uint32]0); $w.Write([uint32]0)
    for ($y = $z - 1; $y -ge 0; $y--) {
        for ($x = 0; $x -lt $z; $x++) {
            $c = $b.GetPixel($x, $y)
            $w.Write([byte]$c.B); $w.Write([byte]$c.G); $w.Write([byte]$c.R); $w.Write([byte]$c.A)
        }
    }
    $maskRow = [int]([Math]::Ceiling($z / 32.0) * 4)
    $w.Write((New-Object byte[] ($maskRow * $z)))
    $w.Flush()
    , $ms.ToArray()
}
$sizes = @(16, 20, 24, 32, 40, 48, 64, 128, 256)
$images = foreach ($z in $sizes) {
    $b = Get-Logo $z
    if ($z -ge 256) {
        $ms = New-Object System.IO.MemoryStream
        $b.Save($ms, [System.Drawing.Imaging.ImageFormat]::Png)
        $bytes = $ms.ToArray()
    } else {
        $bytes = Get-Dib $b
    }
    $b.Dispose()
    , $bytes
}
$fs = [System.IO.File]::Create((Join-Path $Out 'bandoneon-studio.ico'))
$w = New-Object System.IO.BinaryWriter $fs
$w.Write([uint16]0); $w.Write([uint16]1); $w.Write([uint16]$sizes.Count)
$offset = 6 + 16 * $sizes.Count
for ($i = 0; $i -lt $sizes.Count; $i++) {
    $z = $sizes[$i]
    $dim = if ($z -ge 256) { 0 } else { $z }
    $w.Write([byte]$dim); $w.Write([byte]$dim); $w.Write([byte]0); $w.Write([byte]0)
    $w.Write([uint16]1); $w.Write([uint16]32)
    $w.Write([uint32]$images[$i].Length); $w.Write([uint32]$offset)
    $offset += $images[$i].Length
}
foreach ($img in $images) { $w.Write($img) }
$w.Close()
"logo.png and bandoneon-studio.ico written to $Out"