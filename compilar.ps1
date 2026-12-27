# Compila o CursorMotion.exe com o compilador que vem com o Windhawk (ou outro clang++ para MinGW, com -Compiler).
param([string]$Compiler = "$env:ProgramFiles\Windhawk\Compiler\bin\clang++.exe")
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
if (-not (Test-Path $Compiler)) { throw "Compilador não encontrado: $Compiler" }
New-Item -ItemType Directory -Force "$root\assets" | Out-Null

# Icone: tres ponteiros, os de tras mais transparentes. Gravado como arquivo .res, ligado direto no exe.
Add-Type -AssemblyName System.Drawing
function New-IconPng([int]$size) {
    $bmp = New-Object Drawing.Bitmap $size, $size
    $g = [Drawing.Graphics]::FromImage($bmp)
    $g.SmoothingMode = 'AntiAlias'
    $k = $size / 32.0
    $shape = @(0,0, 0,17, 4,13.4, 6.8,19.6, 9.8,18.3, 7,12.2, 12.4,12.2)
    foreach ($copy in @(@(3, 3, 80), @(8, 6, 150), @(14, 9, 255))) {
        $pts = for ($i = 0; $i -lt $shape.Count; $i += 2) {
            New-Object Drawing.PointF (($copy[0] + $shape[$i]) * $k), (($copy[1] + $shape[$i + 1]) * $k)
        }
        $brush = New-Object Drawing.SolidBrush ([Drawing.Color]::FromArgb($copy[2], 110, 140, 255))
        $g.FillPolygon($brush, [Drawing.PointF[]]$pts)
        if ($copy[2] -eq 255) {
            $pen = New-Object Drawing.Pen ([Drawing.Color]::White), ([Math]::Max(1, 1.4 * $k))
            $pen.LineJoin = 'Round'
            $g.DrawPolygon($pen, [Drawing.PointF[]]$pts)
        }
    }
    $g.Dispose()
    $ms = New-Object IO.MemoryStream
    $bmp.Save($ms, [Drawing.Imaging.ImageFormat]::Png)
    return , $ms.ToArray()
}

$out = New-Object IO.MemoryStream
$w = New-Object IO.BinaryWriter $out
function Add-Resource([int]$type, [int]$id, [byte[]]$data) {
    $w.Write([uint32]$data.Length); $w.Write([uint32]32)
    $w.Write([uint16]0xFFFF); $w.Write([uint16]$type)
    $w.Write([uint16]0xFFFF); $w.Write([uint16]$id)
    $w.Write([uint32]0); $w.Write([uint16]0x1030); $w.Write([uint16]0); $w.Write([uint32]0); $w.Write([uint32]0)
    $w.Write($data)
    while ($out.Position % 4) { $w.Write([byte]0) }
}
Add-Resource 0 0 ([byte[]]@())
$sizes = 16, 20, 24, 32, 48, 64, 256
$group = New-Object IO.MemoryStream
$gw = New-Object IO.BinaryWriter $group
$gw.Write([uint16]0); $gw.Write([uint16]1); $gw.Write([uint16]$sizes.Count)
$id = 1
foreach ($s in $sizes) {
    $png = New-IconPng $s
    Add-Resource 3 $id $png
    $gw.Write([byte]($s % 256)); $gw.Write([byte]($s % 256)); $gw.Write([uint16]0)
    $gw.Write([uint16]1); $gw.Write([uint16]32); $gw.Write([uint32]$png.Length); $gw.Write([uint16]$id)
    $id++
}
Add-Resource 14 1 $group.ToArray()
[IO.File]::WriteAllBytes("$root\assets\app.res", $out.ToArray())

& $Compiler -target x86_64-w64-mingw32 -std=c++20 -O2 -Wall -static -s -mwindows `
    -DUNICODE -D_UNICODE -DWINVER=0x0A00 -D_WIN32_WINNT=0x0A00 -DNTDDI_VERSION=0x0A00000C `
    "$root\src\main.cpp" "$root\src\engine.cpp" "$root\assets\app.res" -o "$root\CursorMotion.exe" `
    -lgdi32 -lgdiplus -lshell32 -lshcore -lwinmm -ldwmapi -ladvapi32 -lole32
if ($LASTEXITCODE) { throw 'A compilacao falhou. Se o CursorMotion estiver aberto, feche pela bandeja e tente de novo.' }
Write-Host "Pronto: $root\CursorMotion.exe"
