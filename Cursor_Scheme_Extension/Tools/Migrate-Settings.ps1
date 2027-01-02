param(
    [string]$SettingsPath = 'HKLM:\SOFTWARE\Windhawk\Engine\Mods\local@cursor-scheme-extension\Settings',
    [Parameter(Mandatory)][string]$BackupPath
)

$ErrorActionPreference = 'Stop'
$settingsKey = Get-Item -LiteralPath $SettingsPath
$names = $settingsKey.GetValueNames()
$changes = @{}
if ($names -contains 'cursors.downSelection' -and $names -notcontains 'cursors.selectionArrows') {
    $value = $settingsKey.GetValue('cursors.downSelection')
    if ($settingsKey.GetValueKind('cursors.downSelection') -ne 'DWord' -or $value -notin 0, 1) {
        throw 'Invalid legacy selection setting'
    }
    $changes['cursors.selectionArrows'] = $value
}
# A present choice wins, even if it is zero. Only initial values inherit
# the legacy resize setting. No legacy key is removed.
$defaults = @{
    'arrow'=1; 'help'=1; 'input.pen'=1; 'input.precision'=1
    'input.cell'=0; 'input.text'=1; 'input.marginSelection'=1; 'input.selectionArrows'=1
    'movement.move'=1; 'movement.resize'=1; 'movement.splitters'=1; 'movement.pages'=1
    'movement.special'=0; 'scroll.origin'=1; 'scroll.direction'=1
}
$legacy = @{
    'input.cell'='cell'; 'input.text'='verticalText'; 'input.marginSelection'='marginSelection'
    'input.selectionArrows'='selectionArrows'; 'movement.move'='move'
    'movement.resize'='resize'; 'movement.splitters'='resize'; 'movement.pages'='resize'
    'scroll.origin'='autoscrollOrigin'; 'scroll.direction'='autoscrollArrows'
}
foreach ($field in $defaults.Keys) {
    $key = "cursors.$field"
    if ($names -contains $key) { continue }
    $old = 'cursors.' + $legacy[$field]
    if ($legacy.ContainsKey($field) -and $names -contains $old) {
        $value = $settingsKey.GetValue($old)
        if ($settingsKey.GetValueKind($old) -ne 'DWord' -or $value -notin 0, 1) {
            throw "Invalid legacy setting $old"
        }
        $changes[$key] = $value
    } elseif ($changes.ContainsKey($old)) {
        $changes[$key] = $changes[$old]
    } else {
        $changes[$key] = $defaults[$field]
    }
}
foreach ($key in 'targets.vcl', 'targets.other',
    'indicators.sheets', 'indicators.rotate', 'indicators.formatPainter', 'indicators.contextMenu', 'indicators.handHelp', 'indicators.handBlocked', 'indicators.anchor', 'indicators.disc') {
    if ($names -notcontains $key) { $changes[$key] = 1 }
}
if ($names -notcontains 'indicators.parameters.backplate') {
    $shape = $settingsKey.GetValue('indicators.parameters.shape')
    $changes['indicators.parameters.backplate'] = [int]($shape -in 'circle', 'square')
}
if (!$changes.Count) {
    [pscustomobject]@{ Changed = $false }
    return
}
if (Test-Path -LiteralPath $BackupPath) { throw 'The settings backup already exists' }
$backupDirectory = Split-Path -Parent ([IO.Path]::GetFullPath($BackupPath))
New-Item -ItemType Directory -Path $backupDirectory -Force | Out-Null
& reg.exe export $settingsKey.Name $BackupPath /y | Out-Null
if ($LASTEXITCODE -ne 0 -or !(Test-Path -LiteralPath $BackupPath)) {
    throw 'The settings backup failed'
}
$backupText = Get-Content -LiteralPath $BackupPath -Raw
if (!$backupText.Contains("[$($settingsKey.Name)]")) { throw 'Unexpected backup key' }
foreach ($name in $changes.Keys) {
    New-ItemProperty -LiteralPath $SettingsPath -Name $name -Value $changes[$name] -PropertyType DWord | Out-Null
    if ((Get-ItemPropertyValue -LiteralPath $SettingsPath -Name $name) -ne $changes[$name]) {
        throw "Could not migrate $name"
    }
}
[pscustomobject]@{ Changed = $true; Added = $changes.Count; BackupPath = $BackupPath }
