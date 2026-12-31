param([string]$OutputDirectory)

$ErrorActionPreference = 'Stop'
if (!$OutputDirectory) {
    $OutputDirectory = Join-Path (Split-Path (Split-Path $PSScriptRoot -Parent) -Parent) ('Builds\Cursor_Scheme_Extension\migration-' + [guid]::NewGuid())
}
$testPath = 'HKCU:\Software\DSN\WindhawkTests\' + [guid]::NewGuid()
$tool = Join-Path (Split-Path $PSScriptRoot -Parent) 'Tools\Migrate-Settings.ps1'
try {
    foreach ($move in 0, 1) {
        foreach ($resize in -1, 0, 1) {
            $path = Join-Path $testPath "group-$move-$resize"
            New-Item $path -Force | Out-Null
            $backup = Join-Path $OutputDirectory "group-$move-$resize.reg"
            foreach ($key in 'verticalText','marginSelection','selectionArrows','autoscrollOrigin','autoscrollArrows','move','cell') {
                New-ItemProperty $path -Name "cursors.$key" -PropertyType DWord -Value $move | Out-Null
            }
            if ($resize -ge 0) {
                New-ItemProperty $path -Name 'cursors.resize' -PropertyType DWord -Value $resize | Out-Null
            }
            $result = & $tool -SettingsPath $path -BackupPath $backup
            foreach ($field in 'input.text','input.marginSelection','input.selectionArrows','input.cell',
                                'scroll.origin','scroll.direction','movement.move') {
                if ((Get-ItemPropertyValue $path -Name "cursors.$field") -ne $move) { throw "Lost $field" }
            }
            foreach ($field in 'resize','splitters','pages') {
                $key = "cursors.movement.$field"
                if ((Get-ItemPropertyValue $path -Name $key) -ne [int]($resize -ne 0)) { throw "Lost $field" }
            }
            if ((Get-ItemPropertyValue $path -Name 'cursors.movement.special') -ne 0) { throw 'Special default' }
            Set-ItemProperty $path -Name 'cursors.movement.pages' -Value 0
            Set-ItemProperty $path -Name 'cursors.movement.splitters' -Value 1
            Set-ItemProperty $path -Name 'cursors.movement.special' -Value 1
            $result = & $tool -SettingsPath $path -BackupPath $backup
            if ($result.Changed -or (Get-ItemPropertyValue $path -Name 'cursors.movement.pages') -ne 0 -or
                (Get-ItemPropertyValue $path -Name 'cursors.movement.splitters') -ne 1 -or
                (Get-ItemPropertyValue $path -Name 'cursors.movement.special') -ne 1) {
                throw 'Repeated migration changed independent preferences'
            }
        }
    }
    foreach ($shape in 'none', 'circle', 'square', 'absent') {
        $path = Join-Path $testPath $shape
        New-Item -Path $path -Force | Out-Null
        if ($shape -ne 'absent') {
            New-ItemProperty $path -Name 'indicators.parameters.shape' -Value $shape | Out-Null
        }
        New-ItemProperty $path -Name 'indicators.parameters.color.icon' -Value '#002244' | Out-Null
        $backup = Join-Path $OutputDirectory "$shape.reg"
        $result = & $tool -SettingsPath $path -BackupPath $backup
        $key = 'indicators.parameters.backplate'
        $expected = [int]($shape -in 'circle', 'square')
        if ((Get-ItemPropertyValue $path -Name $key) -ne $expected) { throw "Shape $shape" }
        Set-ItemProperty $path -Name $key -Value (1-$expected)
        $result = & $tool -SettingsPath $path -BackupPath $backup
        if ($result.Changed -or (Get-ItemPropertyValue $path -Name $key) -eq $expected -or
            (Get-ItemPropertyValue $path -Name 'indicators.parameters.color.icon') -ne '#002244') {
            throw "Repeat $shape"
        }
    }
    foreach ($value in 0, 1) {
        $path = Join-Path $testPath "legacy-$value"
        New-Item -Path $path -Force | Out-Null
        New-ItemProperty -LiteralPath $path -Name 'cursors.downSelection' -Value $value -PropertyType DWord | Out-Null
        $backup = Join-Path $OutputDirectory "legacy-$value.reg"
        $result = & $tool -SettingsPath $path -BackupPath $backup
        if ((Get-ItemPropertyValue $path -Name 'cursors.input.selectionArrows') -ne $value) { throw 'Legacy selection' }
        if (!$result.Changed -or (Get-ItemPropertyValue -LiteralPath $path -Name 'cursors.selectionArrows') -ne $value) {
            throw "Migration did not preserve value $value"
        }
        $hash = (Get-FileHash -LiteralPath $backup).Hash
        $result = & $tool -SettingsPath $path -BackupPath $backup
        if ($result.Changed -or (Get-FileHash -LiteralPath $backup).Hash -ne $hash) {
            throw 'Repeated migration changed settings or overwrote the backup'
        }
    }
    $path = Join-Path $testPath 'current'
    New-Item -Path $path -Force | Out-Null
    New-ItemProperty -LiteralPath $path -Name 'cursors.downSelection' -Value 1 -PropertyType DWord | Out-Null
    New-ItemProperty -LiteralPath $path -Name 'cursors.selectionArrows' -Value 0 -PropertyType DWord | Out-Null
    New-ItemProperty -LiteralPath $path -Name 'targets.other' -Value 0 -PropertyType DWord | Out-Null
    $result = & $tool -SettingsPath $path -BackupPath (Join-Path $OutputDirectory 'current.reg')
    if ((Get-ItemPropertyValue -LiteralPath $path -Name 'targets.other') -ne 0 -or
        (Get-ItemPropertyValue -LiteralPath $path -Name 'cursors.selectionArrows') -ne 0) {
        throw 'Migration overwrote an existing preference'
    }
    $path = Join-Path $testPath 'fresh'
    New-Item -Path $path -Force | Out-Null
    $result = & $tool -SettingsPath $path -BackupPath (Join-Path $OutputDirectory 'fresh.reg')
    if (!$result.Changed -or (Get-ItemPropertyValue -LiteralPath $path -Name 'targets.other') -ne 1 -or
        (Get-ItemPropertyValue -LiteralPath $path -Name 'targets.vcl') -ne 1) {
        throw 'Missing source defaults'
    }
    if ((Get-ItemPropertyValue $path -Name 'indicators.sheets') -ne 1) { throw 'Missing sheets' }
    Set-ItemProperty $path -Name 'indicators.sheets' -Value 0
    $result = & $tool -SettingsPath $path -BackupPath (Join-Path $OutputDirectory 'fresh.reg')
    if ($result.Changed -or (Get-ItemPropertyValue $path -Name 'indicators.sheets') -ne 0) {
        throw 'Sheet preference reset'
    }
    'settings-migration: PASS (disabled, enabled, repeated, existing, fresh)'
} finally {
    if (Test-Path -LiteralPath $testPath) { Remove-Item -LiteralPath $testPath -Recurse -Force }
}
