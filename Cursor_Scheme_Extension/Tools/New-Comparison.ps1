<#
Renders the comparison offscreen from Windows and Office resources and installed
Poise Amber files. Does not launch Office, install the mod or change the scheme.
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
if (!$cursorRows.Count -or $cursorRows.Count % 2 -or $cursorSizes.Count -ne 3 * $cursorRows.Count) {
    throw 'Incomplete comparison'
}
$cursorHalf = [int]($cursorRows.Count / 2)
$cursorGroups = ($cursorRows[0..($cursorHalf-1)] | Group-Object Group).Count
$cursorRowHeight = 56
$cursorHeaderHeight = 48
$cursorWidth = 920
$cursorHeight = 24 + $cursorGroups * $cursorHeaderHeight + $cursorRowHeight * $cursorHalf
$cursorBitmap = [System.Drawing.Bitmap]::new($cursorWidth * 2, $cursorHeight * 2)
$cursorGraphics = [System.Drawing.Graphics]::FromImage($cursorBitmap)
$cursorGraphics.Clear([System.Drawing.ColorTranslator]::FromHtml('#0d1117'))
$cursorGraphics.ScaleTransform(2, 2)
$cursorGraphics.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::AntiAliasGridFit
$cursorGraphics.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
$cursorGraphics.PixelOffsetMode = [System.Drawing.Drawing2D.PixelOffsetMode]::Half
$cursorText, $cursorMuted, $cursorAero, $cursorAmber, $cursorHeading = @(
    '#c9d1d9','#9da7b3','#79c0ff','#ffbf49','#f0f6fc'
) | ForEach-Object { [System.Drawing.SolidBrush]::new([System.Drawing.ColorTranslator]::FromHtml($_)) }
$cursorLine = [System.Drawing.Pen]::new([System.Drawing.ColorTranslator]::FromHtml('#28303a'), 1)
$cursorTitle = [System.Drawing.Font]::new('Segoe UI', 17, [System.Drawing.FontStyle]::Bold, [System.Drawing.GraphicsUnit]::Pixel)
$cursorLabel = [System.Drawing.Font]::new('Segoe UI', 15, [System.Drawing.FontStyle]::Regular, [System.Drawing.GraphicsUnit]::Pixel)
$cursorColumn = [System.Drawing.Font]::new('Segoe UI Semibold', 14, [System.Drawing.FontStyle]::Regular, [System.Drawing.GraphicsUnit]::Pixel)
$cursorCenter = [System.Drawing.StringFormat]::new()
$cursorCenter.Alignment = [System.Drawing.StringAlignment]::Center
$cursorCenter.LineAlignment = [System.Drawing.StringAlignment]::Center
$cursorLeft = $cursorCenter.Clone()
$cursorLeft.Alignment = [System.Drawing.StringAlignment]::Near

function Draw-ComparisonText([string]$Text, $Font, $Brush, [single]$X, [single]$Y, $Format) {
    $cursorGraphics.DrawString($Text, $Font, $Brush, [System.Drawing.PointF]::new($X,$Y), $Format)
}

try {
    $columns = @('original','aero','poise')
    $centers = @(185,275,372)
    $cursorGraphics.DrawLine($cursorLine, 460, 20, 460, ($cursorHeight - 20))
    for ($panel = 0; $panel -lt 2; $panel++) {
        $x = 22 + $panel * 460
        $y = 8
        $group = ''
        for ($i = 0; $i -lt $cursorHalf; $i++) {
            $row = $cursorRows[$panel * $cursorHalf + $i]
            if ($row.Group -ne $group) {
                $group = $row.Group
                Draw-ComparisonText $group $cursorTitle $cursorHeading $x ($y+21) $cursorLeft
                Draw-ComparisonText 'Original' $cursorColumn $cursorMuted ($x+$centers[0]) ($y+21) $cursorCenter
                Draw-ComparisonText 'Aero' $cursorColumn $cursorAero ($x+$centers[1]) ($y+21) $cursorCenter
                Draw-ComparisonText 'Poise Amber' $cursorColumn $cursorAmber ($x+$centers[2]) ($y+21) $cursorCenter
                $cursorGraphics.DrawLine($cursorLine, $x, ($y+41), ($x+416), ($y+41))
                $y += $cursorHeaderHeight
            }
            $mid = $y + $cursorRowHeight / 2
            Draw-ComparisonText $row.Caption $cursorLabel $cursorText $x $mid $cursorLeft
            for ($col = 0; $col -lt $columns.Count; $col++) {
                $name = "$($columns[$col])-$($row.Index)"
                $image = [System.Drawing.Image]::FromFile((Join-Path $cursorSprites "$name.png"))
                try {
                    $ratio = 48 / $cursorSizes[$name]
                    $width = [Math]::Round($image.Width * $ratio * 2) / 2
                    $height = [Math]::Round($image.Height * $ratio * 2) / 2
                    $rect = [System.Drawing.RectangleF]::new(
                        ($x + $centers[$col] - $width/2), ($mid - $height/2), $width, $height)
                    $cursorGraphics.DrawImage($image, $rect)
                } finally { $image.Dispose() }
            }
            $y += $cursorRowHeight
        }
        if ($y -ne $cursorHeight - 16) { throw 'Unbalanced comparison panels' }
    }
    $cursorBitmap.Save($cursorOutput, [System.Drawing.Imaging.ImageFormat]::Png)
} finally {
    foreach ($resource in @($cursorGraphics,$cursorBitmap,$cursorText,$cursorMuted,$cursorHeading,
            $cursorAero,$cursorAmber,$cursorLine,$cursorTitle,$cursorLabel,$cursorColumn,$cursorCenter,$cursorLeft)) {
        $resource.Dispose()
    }
}
Get-Item -LiteralPath $cursorOutput | Select-Object FullName,Length
