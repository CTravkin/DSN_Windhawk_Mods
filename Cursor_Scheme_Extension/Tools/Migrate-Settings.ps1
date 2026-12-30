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
