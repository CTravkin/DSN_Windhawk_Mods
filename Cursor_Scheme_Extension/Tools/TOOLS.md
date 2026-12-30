# Cursor Scheme Extension tools

| Tool | Purpose |
| --- | --- |
| `Extract-Comparison.cpp` | Render Office, Windows, OLE and scheme pointers at 48, 96 or 128 px using the indicator renderer from the mod |
| `New-Comparison.ps1` | Build the nine-row comparison in `Assets/Previews/Comparison.png` with a common scale for all schemes |
| `Migrate-Settings.ps1` | Migrate the background shape, migrate the grouped pointer settings including splitters and page margins and initialize missing source and action switches, after exporting a verified registry backup |

Run `Migrate-Settings.ps1 -BackupPath <new-backup.reg>` before compiling the updated local mod in the system Windhawk installation. An elevated PowerShell session is required for the default machine-wide registry path. Use `-SettingsPath` for another local mod ID. An existing new preference takes precedence; the old value remains available for rollback.
