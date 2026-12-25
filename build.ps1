param([string]$Watcom = $env:WATCOM)
$ErrorActionPreference = 'Stop'
if (-not $Watcom -or -not (Test-Path (Join-Path $Watcom 'binnt64\wcl.exe'))) { throw 'Open Watcom directory required: .\build.ps1 -Watcom C:\path\to\watcom' }
$env:WATCOM = $Watcom
$env:PATH = "$(Join-Path $Watcom 'binnt64');$(Join-Path $Watcom 'binnt');$env:PATH"
$env:INCLUDE = Join-Path $Watcom 'h'
Push-Location $PSScriptRoot
try { & wcl -q '-bt=dos' -ms -k16384 '-fe=MC98.EXE' src\mc98.c; if ($LASTEXITCODE -ne 0) { throw "wcl failed: $LASTEXITCODE" } } finally { Pop-Location }
