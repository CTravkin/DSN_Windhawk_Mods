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

# Keep the order of first appearance in the native list. A pair of cards
# occupies one row, sized to the taller card.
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
$heading = 132
$step = 156
$padding = 40
$height = 0
$positions = for ($i = 0; $i -lt $groups.Count; $i += 2) {
    $rows = $cards[$groups[$i]].Count
    if ($i + 1 -lt $groups.Count) {
        $rows = [Math]::Max($rows, $cards[$groups[$i + 1]].Count)
    }
    $h = $heading + $step * $rows + $padding
    [pscustomobject]@{ Top = $height; Height = $h }
    $height += $h + $gap
}
$height -= $gap
$bitmap = [System.Drawing.Bitmap]::new($width, $height)
$surface = [System.Drawing.Graphics]::FromImage($bitmap)
$surface.Clear([System.Drawing.Color]::Transparent)
$surface.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::AntiAliasGridFit
$surface.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
$surface.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
$surface.PixelOffsetMode = [System.Drawing.Drawing2D.PixelOffsetMode]::Half
$defaultDot, $aeroDot, $poiseDot, $edge, $paper, $label, $ink = @(
    '#98A4B0', '#008BDF', '#F7A000', '#D1D9E0', '#FFFFFF', '#4C5969', '#17212D'
) | ForEach-Object { [System.Drawing.SolidBrush]::new([System.Drawing.ColorTranslator]::FromHtml($_)) }
$titleFont = [System.Drawing.Font]::new('Segoe UI Semibold', 47, [System.Drawing.GraphicsUnit]::Pixel)
$headerFont = [System.Drawing.Font]::new('Segoe UI Semibold', 34, [System.Drawing.GraphicsUnit]::Pixel)
$rowFont = [System.Drawing.Font]::new('Segoe UI', 36, [System.Drawing.GraphicsUnit]::Pixel)
$center = [System.Drawing.StringFormat]::new()
$center.Alignment = [System.Drawing.StringAlignment]::Center
$center.LineAlignment = [System.Drawing.StringAlignment]::Center
$left = $center.Clone()
$left.Alignment = [System.Drawing.StringAlignment]::Near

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
        } finally {
            $path.Dispose()
        }
    }
}

function Draw-ComparisonText([string]$Text, $Font, $Brush, [single]$X, [single]$Y, $Format) {
    $limit = if ($Format.Alignment -eq [System.Drawing.StringAlignment]::Near) { $labelWidth - 44 } else { $cellWidth - 28 }
    if ($surface.MeasureString($Text,$Font).Width -gt $limit) { throw "Caption too wide: $Text" }
    $surface.DrawString($Text, $Font, $Brush, [System.Drawing.PointF]::new($X,$Y), $Format)
}

try {
    $columns = [ordered]@{original='Default'; aero='Aero'; poise='Poise'}
    $dots = @{original=$defaultDot; aero=$aeroDot; poise=$poiseDot}
    for ($i = 0; $i -lt $groups.Count; $i++) {
        $position = $positions[$i -shr 1]
        $x = ($i % 2) * ($cardWidth + $gap)
        $y = $position.Top
        $group = $groups[$i]
        Draw-ComparisonCard $x $y $position.Height
        Draw-ComparisonText $group $titleFont $ink ($x+42) ($y+74) $left
        $cx = $x + $labelWidth + $cellWidth/2
        foreach ($column in $columns.Keys) {
            # Center the marker and its caption together over the pointers.
            $textWidth = $surface.MeasureString($columns[$column], $headerFont).Width
            $dotX = $cx - $textWidth/2 - 12
            $surface.FillEllipse($dots[$column], [single]$dotX, [single]($y+70), 17, 17)
            Draw-ComparisonText $columns[$column] $headerFont $label ($cx+14) ($y+76) $center
            $cx += $cellWidth
        }
        $mid = $y + $heading + $step/2
        foreach ($row in $cards[$group]) {
            Draw-ComparisonText $row.Caption $rowFont $label ($x+44) $mid $left
            $cx = $x + $labelWidth + $cellWidth/2
            foreach ($column in $columns.Keys) {
                $name = "$column-$($row.Index)"
                $image = [System.Drawing.Image]::FromFile((Join-Path $cursorSprites "$name.png"))
                try {
                    $ratio = 128 / $cursorSizes[$name]
                    $w = [Math]::Round($image.Width * $ratio)
                    $h = [Math]::Round($image.Height * $ratio)
                    if ($w -gt $cellWidth -or $h -gt $step) { throw "Cursor too large: $name" }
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
    foreach ($resource in @($surface,$bitmap,$defaultDot,$aeroDot,$poiseDot,$edge,$paper,$label,$ink,
            $titleFont,$headerFont,$rowFont,$center,$left)) {
        $resource.Dispose()
    }
}
Get-Item -LiteralPath $cursorOutput | Select-Object FullName,Length
