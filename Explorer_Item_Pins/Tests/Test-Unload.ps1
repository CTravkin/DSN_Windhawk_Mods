[CmdletBinding()]
param(
    [string]$Compiler = (Join-Path $env:ProgramFiles 'Windhawk\Compiler\bin\clang++.exe')
)

$ErrorActionPreference = 'Stop'
$repoRoot = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..\..')).Path
$buildRoot = Join-Path $repoRoot 'Builds\Explorer_Item_Pins\Tests'
$work = Join-Path $buildRoot ('unload-' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $work | Out-Null
New-Item -ItemType File -Path (Join-Path $work 'sample.txt') | Out-Null
$exe = Join-Path $work 'unload.exe'
$source = Join-Path $PSScriptRoot 'unload.cpp'

# Keep the real shell callbacks and unload entry points. Stub only the Windhawk API.
& $Compiler --target=x86_64-w64-mingw32 -std=c++23 -DUNICODE -D_UNICODE -D_WIN32_WINNT=0x0A00 -DWINVER=0x0A00 -DNTDDI_VERSION=0x0A000008 -DWH_MOD -DWH_EDITING -municode -static -o $exe $source -lruntimeobject -lole32 -loleaut32 -lshell32 -lshlwapi -luuid -lgdi32 -lcomctl32 -ladvapi32 -ld2d1
if ($LASTEXITCODE -ne 0) { throw "Compilation failed with exit code $LASTEXITCODE" }
& $exe $work
if ($LASTEXITCODE -ne 0) { throw "Unload test failed with exit code $LASTEXITCODE" }

if ((Resolve-Path -LiteralPath $work).Path -ne $work -or [IO.Path]::GetDirectoryName($work) -ne $buildRoot) {
    throw "Unexpected cleanup path: $work"
}
Remove-Item -LiteralPath $work -Recurse
