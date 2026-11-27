# Uygulama ikonunu (src\app.ico) uretir / generates the app icon.
# Calistirma / run:  powershell -NoProfile -ExecutionPolicy Bypass -File tools\make-icon.ps1
# Tasarim: arkada klavye, onde fare, solda "Hz"; siyah zemin, kirli beyaz cizgi.
Add-Type -AssemblyName System.Drawing

$root  = Split-Path -Parent $PSScriptRoot
$out   = Join-Path $root 'src\app.ico'
$sizes = 16, 20, 24, 32, 40, 48, 64, 96, 128, 256

$fg = [System.Drawing.Color]::FromArgb(255, 232, 228, 218)   # kirli beyaz
$bg = [System.Drawing.Color]::FromArgb(255, 14, 14, 14)      # siyah zemin
$dim = [System.Drawing.Color]::FromArgb(255, 120, 118, 112)  # soluk tuslar

function New-RoundRect([single]$x, [single]$y, [single]$w, [single]$h, [single]$r) {
    $p = New-Object System.Drawing.Drawing2D.GraphicsPath
    $d = 2 * $r
    $p.AddArc($x, $y, $d, $d, 180, 90)
    $p.AddArc($x + $w - $d, $y, $d, $d, 270, 90)
    $p.AddArc($x + $w - $d, $y + $h - $d, $d, $d, 0, 90)
    $p.AddArc($x, $y + $h - $d, $d, $d, 90, 90)
    $p.CloseFigure()
    return $p
}

function Render([int]$s) {
    $bmp = New-Object System.Drawing.Bitmap $s, $s, ([System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.SmoothingMode = 'AntiAlias'
    $g.PixelOffsetMode = 'HighQuality'
    $g.TextRenderingHint = 'AntiAliasGridFit'
    $g.Clear([System.Drawing.Color]::Transparent)

    $k = $s / 256.0                      # 256 birimlik tasarim olcegi
    $small = $s -le 24
    $line = [Math]::Max(1.0, 9 * $k)
    if ($small) { $line = [Math]::Max(1.0, $s / 14.0) }

    # zemin karosu
    $tile = New-RoundRect 0 0 ($s - 0.5) ($s - 0.5) (44 * $k)
    $g.FillPath((New-Object System.Drawing.SolidBrush $bg), $tile)
    if (-not $small) {
        $g.DrawPath((New-Object System.Drawing.Pen ([System.Drawing.Color]::FromArgb(255, 60, 60, 58)), ([Math]::Max(1.0, 3 * $k))), $tile)
    }

    $pen = New-Object System.Drawing.Pen $fg, $line
    $pen.LineJoin = 'Round'
    $bgBrush = New-Object System.Drawing.SolidBrush $bg
    $fgBrush = New-Object System.Drawing.SolidBrush $fg

    # ---- arkada klavye ----
    $kx = 30 * $k; $ky = 40 * $k; $kw = 196 * $k; $kh = 100 * $k
    # kucuk boyutlarda (16-24 px) klavye cizilmez; yalnizca fare + Hz
    if (-not $small) { $g.DrawPath($pen, (New-RoundRect $kx $ky $kw $kh (16 * $k))) }
    if (-not $small) {
        $keyBrush = New-Object System.Drawing.SolidBrush $dim
        $kk = 17 * $k; $gap = 7 * $k
        for ($row = 0; $row -lt 3; $row++) {
            $y = $ky + 18 * $k + $row * ($kk + $gap)
            $n = 7
            if ($row -eq 2) { $n = 1 }
            for ($i = 0; $i -lt $n; $i++) {
                $x = $kx + 20 * $k + $i * ($kk + $gap)
                if ($row -eq 1) { $x += 10 * $k }
                $w = $kk
                if ($row -eq 2) { $x = $kx + 44 * $k; $w = 100 * $k }   # bosluk tusu
                $g.FillPath($keyBrush, (New-RoundRect $x $y $w $kk (4 * $k)))
            }
        }
    }

    # ---- onde fare (klavyeyi ortecek sekilde dolu) ----
    $mx = 152 * $k; $my = 98 * $k; $mw = 78 * $k; $mh = 130 * $k
    if ($small) { $mx = $s * 0.58; $my = $s * 0.14; $mw = $s * 0.34; $mh = $s * 0.72 }
    $mouse = New-RoundRect $mx $my $mw $mh ($mw / 2 - 0.01)
    $g.FillPath($bgBrush, $mouse)
    # fare cevresinde klavyeden ayiran bosluk
    $gapPen = New-Object System.Drawing.Pen $bg, ($line * 2.6)
    $g.DrawPath($gapPen, $mouse)
    $g.DrawPath($pen, $mouse)
    $cx = $mx + $mw / 2
    $g.DrawLine($pen, $cx, $my + $line, $cx, $my + $mh * 0.38)                 # tus ayrimi
    $g.DrawLine($pen, $mx + 2 * $k, $my + $mh * 0.38, $mx + $mw - 2 * $k, $my + $mh * 0.38)
    if (-not $small) {
        $g.FillPath($fgBrush, (New-RoundRect ($cx - 6 * $k) ($my + 16 * $k) (12 * $k) (22 * $k) (6 * $k)))  # tekerlek
    }

    # ---- "Hz" ----
    $fs = 84 * $k
    if ($small) { $fs = $s * 0.40 }
    $font = New-Object System.Drawing.Font 'Segoe UI', $fs, ([System.Drawing.FontStyle]::Bold), ([System.Drawing.GraphicsUnit]::Pixel)
    $sf = New-Object System.Drawing.StringFormat
    $sf.Alignment = 'Center'; $sf.LineAlignment = 'Center'; $sf.FormatFlags = 'NoWrap, NoClip'
    $rect = New-Object System.Drawing.RectangleF (8 * $k), (146 * $k), (148 * $k), (96 * $k)
    if ($small) {
        $rect = New-Object System.Drawing.RectangleF (-$s * 0.04), ($s * 0.04), ($s * 0.66), $s
    }
    if ($small) {
        # kucuk boyutta yazi yolu olarak cizilir (ipucu/kirpma sorunu olmasin)
        $tp = New-Object System.Drawing.Drawing2D.GraphicsPath
        $tp.AddString('Hz', $font.FontFamily, [int][System.Drawing.FontStyle]::Bold, $fs, (New-Object System.Drawing.PointF 0, 0), [System.Drawing.StringFormat]::GenericTypographic)
        $bb = $tp.GetBounds()
        $m = New-Object System.Drawing.Drawing2D.Matrix
        $m.Translate([single](($s * 0.56 - $bb.Width) / 2 - $bb.X), [single](($s - $bb.Height) / 2 - $bb.Y))
        $tp.Transform($m)
        $g.FillPath($fgBrush, $tp)
    } else {
        $g.DrawString('Hz', $font, $fgBrush, $rect, $sf)
    }

    $g.Dispose()
    $ms = New-Object System.IO.MemoryStream
    $bmp.Save($ms, [System.Drawing.Imaging.ImageFormat]::Png)
    $bmp.Dispose()
    return , $ms.ToArray()
}

$images = @()
foreach ($s in $sizes) { $images += , (Render $s) }

# ICO dosyasi: PNG girdileri (Windows Vista ve sonrasi)
$fs = [System.IO.File]::Create($out)
$w = New-Object System.IO.BinaryWriter $fs
$w.Write([UInt16]0); $w.Write([UInt16]1); $w.Write([UInt16]$sizes.Count)
$offset = 6 + 16 * $sizes.Count
for ($i = 0; $i -lt $sizes.Count; $i++) {
    $s = $sizes[$i]; $b = $images[$i]
    $d = $s; if ($s -ge 256) { $d = 0 }
    $w.Write([byte]$d); $w.Write([byte]$d); $w.Write([byte]0); $w.Write([byte]0)
    $w.Write([UInt16]1); $w.Write([UInt16]32)
    $w.Write([UInt32]$b.Length); $w.Write([UInt32]$offset)
    $offset += $b.Length
}
foreach ($b in $images) { $w.Write($b) }
$w.Close()

# onizleme / preview
$prev = Join-Path $root 'docs\icon.png'
[System.IO.File]::WriteAllBytes($prev, $images[-1])
Write-Host "Olusturuldu: $out"
