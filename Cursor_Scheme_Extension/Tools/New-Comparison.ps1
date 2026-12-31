<#
Renders the comparison offscreen from Windows and Office resources and installed
Poise files. Does not launch Office, install the mod or change the scheme.
Requires Windows x64, the Windhawk compiler and desktop Word and Excel.
#>
[CmdletBinding()]
param(
    [string]$OutputDirectory = (Join-Path $PSScriptRoot '..\Assets\Previews'),
    [string]$WindowsCursors = (Join-Path $env:WINDIR 'Cursors'),
    [string]$PoiseDirectory = (Join-Path $env:LOCALAPPDATA 'Poise\Poise Amber'),
    [string]$OfficeDirectory = (Join-Path $env:ProgramFiles 'Microsoft Office\root\Office16'),
    [string]$CompilerRoot = 'C:\Program Files\Windhawk\Compiler'
)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$cursorProject = Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$cursorBuild = Join-Path $cursorProject 'Builds\Cursor_Scheme_Extension\Comparison'
$cursorSprites = Join-Path $cursorBuild 'Sprites'
New-Item -ItemType Directory -Path $cursorBuild,$cursorSprites,$OutputDirectory -Force | Out-Null
$cursorExecutable = Join-Path $cursorBuild 'Extract-Comparison.exe'
$cursorCompilerArguments = @(
    '-target', 'x86_64-w64-windows-gnu', '-std=c++23', '-static', '-municode', '-O2',
    '-DUNICODE', '-D_UNICODE', '-DWH_MOD', '-DWH_EDITING',
    '-D_WIN32_WINNT=0x0A00', '-DWINVER=0x0A00',
    '-I', (Join-Path $CompilerRoot 'include'),
    (Join-Path $PSScriptRoot 'Extract-Comparison.cpp'),
    '-lgdiplus', '-lole32', '-lgdi32', '-ladvapi32', '-lshell32', '-o', $cursorExecutable
)
& (Join-Path $CompilerRoot 'bin\clang++.exe') @cursorCompilerArguments
if ($LASTEXITCODE -ne 0) { throw 'Comparison renderer compilation failed' }
$cursorNativeArguments = @($cursorSprites,$WindowsCursors,$PoiseDirectory,$OfficeDirectory)
foreach ($cursorArgument in $cursorNativeArguments) {
    if ($cursorArgument.Contains('"') -or $cursorArgument.EndsWith('\')) {
        throw 'Comparison paths must not contain quotes or end in a backslash'
    }
    if (-not (Test-Path -LiteralPath $cursorArgument)) { throw "Missing comparison input: $cursorArgument" }
}
$cursorQuotedArguments = ($cursorNativeArguments | ForEach-Object { '"' + $_ + '"' }) -join ' '
$cursorProcess = Start-Process -FilePath $cursorExecutable -ArgumentList $cursorQuotedArguments `
    -WindowStyle Hidden -PassThru `
    -RedirectStandardOutput (Join-Path $cursorBuild 'Extract.log') `
    -RedirectStandardError (Join-Path $cursorBuild 'Extract.err')
if (-not $cursorProcess.WaitForExit(20000)) {
    Stop-Process -Id $cursorProcess.Id
    throw 'Comparison renderer timed out'
}
$cursorLog = Get-Content -LiteralPath (Join-Path $cursorBuild 'Extract.log')
if ($cursorProcess.ExitCode -ne 0) {
    $cursorLog | Select-Object -Last 3
    Get-Content -LiteralPath (Join-Path $cursorBuild 'Extract.err')
    throw "Comparison renderer exited $($cursorProcess.ExitCode)"
}

$cursorOutput = Join-Path $OutputDirectory 'Comparison.png'
$cursorRows = @($cursorLog | Where-Object { $_.StartsWith("Row`t") } |
    ConvertFrom-Csv -Delimiter "`t" -Header Kind,Index,Group,Caption,Module,Resource,Slot)
$cursorSizes = @{}
foreach ($entry in $cursorLog) {
    if ($entry -match '^([\w-]+): canvas (\d+)x(\d+)') {
        # The mod can expand the canvas or draw standalone rotation handles
        # at 75%. Keep the nominal scale of the input rather than fitting ink.
        $cursorSizes[$Matches[1]] = if ([int]$Matches[3] -le 48) { [int]$Matches[3] } else { 128 }
    }
}
if (!$cursorRows.Count -or $cursorSizes.Count -ne 3 * $cursorRows.Count) {
    throw 'Incomplete comparison'
}

# Keep the native order, alternating between two independent columns.
$cards = [ordered]@{}
foreach ($row in $cursorRows) {
    if (!$cards.Contains($row.Group)) { $cards[$row.Group] = @() }
    $cards[$row.Group] += $row
}
$groups = @($cards.Keys)
$width = 2076
$gap = 48
$cardWidth = ($width - $gap) / 2
$labelWidth = 370
$cellWidth = ($cardWidth - 32 - $labelWidth) / 3
$heading = 112
$step = 148
# Leave room between rows for indicators that extend beyond the nominal canvas.
$cursorSize = 112
$padding = 26
$tops = @(0,0)
$positions = for ($i = 0; $i -lt $groups.Count; $i++) {
    $column = $i % 2
    $h = $heading + $step * $cards[$groups[$i]].Count + $padding
    [pscustomobject]@{ Top = $tops[$column]; Height = $h }
    $tops[$column] += $h + $gap
}
$height = [Math]::Max($tops[0], $tops[1]) - $gap
$bitmap = [System.Drawing.Bitmap]::new($width, $height)
$surface = [System.Drawing.Graphics]::FromImage($bitmap)
$surface.Clear([System.Drawing.Color]::Transparent)
$surface.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::AntiAliasGridFit
$surface.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
$surface.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
$surface.PixelOffsetMode = [System.Drawing.Drawing2D.PixelOffsetMode]::Half
# GitHub Primer light: bgColor-muted, borderColor-default, bgColor-default,
# fgColor-muted and fgColor-default. Use the Windows faces in its sans-serif stack.
$rail, $edge, $paper, $label, $ink = @(
    '#F6F8FA', '#D1D9E0', '#FFFFFF', '#59636E', '#1F2328'
) | ForEach-Object { [System.Drawing.SolidBrush]::new([System.Drawing.ColorTranslator]::FromHtml($_)) }
$titleFont = [System.Drawing.Font]::new('Segoe UI Semibold', 44, [System.Drawing.GraphicsUnit]::Pixel)
$headerFont = [System.Drawing.Font]::new('Segoe UI Semibold', 34, [System.Drawing.GraphicsUnit]::Pixel)
$rowFont = [System.Drawing.Font]::new('Segoe UI', 39, [System.Drawing.GraphicsUnit]::Pixel)
$center = [System.Drawing.StringFormat]::new()
$center.Alignment = [System.Drawing.StringAlignment]::Center
$center.LineAlignment = [System.Drawing.StringAlignment]::Center

function Draw-ComparisonCard([int]$X, [int]$Y, [int]$Height) {
    # Use the Poise light card with a 3 px border and an 18 px outer radius.
    foreach ($inset in 0,3) {
        $path = [System.Drawing.Drawing2D.GraphicsPath]::new()
        try {
            $d = 2 * (18 - $inset)
            $x0 = $X + $inset
            $y0 = $Y + $inset
            $x1 = $X + $cardWidth - $inset - $d
            $y1 = $Y + $Height - $inset - $d
            $path.AddArc($x0, $y0, $d, $d, 180, 90)
            $path.AddArc($x1, $y0, $d, $d, 270, 90)
            $path.AddArc($x1, $y1, $d, $d, 0, 90)
            $path.AddArc($x0, $y1, $d, $d, 90, 90)
            $path.CloseFigure()
            $brush = if ($inset) { $paper } else { $edge }
            $surface.FillPath($brush, $path)
            if ($inset) {
                # Clip the tint to the label column, preserving the rounded corners.
                $saved = $surface.Save()
                $surface.SetClip([System.Drawing.Rectangle]::new($X,$Y,$labelWidth,$Height))
                $surface.FillPath($rail, $path)
                $surface.Restore($saved)
            }
        } finally {
            $path.Dispose()
        }
    }
}

function Draw-ComparisonText([string]$Text, $Font, $Brush, [single]$X, [single]$Y, [int]$Limit) {
    if ($surface.MeasureString($Text,$Font).Width -gt $Limit) { throw "Caption too wide: $Text" }
    $surface.DrawString($Text, $Font, $Brush, [System.Drawing.PointF]::new($X,$Y), $center)
}

try {
    $columns = [ordered]@{original='Default'; aero='Aero'; poise='Poise'}
    for ($i = 0; $i -lt $groups.Count; $i++) {
        $position = $positions[$i]
        $x = ($i % 2) * ($cardWidth + $gap)
        $y = $position.Top
        $group = $groups[$i]
        Draw-ComparisonCard $x $y $position.Height
        $labelCenter = $x + $labelWidth/2
        Draw-ComparisonText $group $titleFont $ink $labelCenter ($y+61) ($labelWidth-44)
        $cx = $x + $labelWidth + $cellWidth/2
        foreach ($column in $columns.Keys) {
            Draw-ComparisonText $columns[$column] $headerFont $label $cx ($y+62) $cellWidth
            $cx += $cellWidth
        }
        $mid = $y + $heading + $step/2
        foreach ($row in $cards[$group]) {
            Draw-ComparisonText $row.Caption $rowFont $ink $labelCenter $mid ($labelWidth-44)
            $cx = $x + $labelWidth + $cellWidth/2
            foreach ($column in $columns.Keys) {
                $name = "$column-$($row.Index)"
                $image = [System.Drawing.Image]::FromFile((Join-Path $cursorSprites "$name.png"))
                try {
                    $ratio = $cursorSize / $cursorSizes[$name]
                    $w = [Math]::Round($image.Width * $ratio)
                    $h = [Math]::Round($image.Height * $ratio)
                    if ($w -gt $cellWidth -or $h -gt $step - 20) { throw "Cursor too large: $name" }
                    $rect = [System.Drawing.Rectangle]::new(($cx-$w/2), ($mid-$h/2), $w, $h)
                    $surface.DrawImage($image, $rect)
                } finally { $image.Dispose() }
                $cx += $cellWidth
            }
            $mid += $step
        }
    }
    $bitmap.Save($cursorOutput, [System.Drawing.Imaging.ImageFormat]::Png)
} finally {
    foreach ($resource in @($surface,$bitmap,$rail,$edge,$paper,$label,$ink,
            $titleFont,$headerFont,$rowFont,$center)) {
        $resource.Dispose()
    }
}
Get-Item -LiteralPath $cursorOutput | Select-Object FullName,Length
