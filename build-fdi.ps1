param(
    [string]$Watcom = $env:WATCOM,
    [Parameter(Mandatory = $true)][string]$CleanBios,
    [string]$BootImage = '',
    [switch]$NoAutoExec
)
$ErrorActionPreference = 'Stop'
$project = $PSScriptRoot
$build = Join-Path $project 'dist\fdi-build'
$files = Join-Path $build 'files'
New-Item -ItemType Directory -Force (Join-Path $build 'src'), $files | Out-Null
Copy-Item (Join-Path $project 'src\mc98.c') (Join-Path $build 'src\mc98.c') -Force
Copy-Item (Join-Path $project 'src\file_copy.inc') (Join-Path $build 'src\file_copy.inc') -Force
Copy-Item (Join-Path $project 'src\drive_list.inc') (Join-Path $build 'src\drive_list.inc') -Force
Copy-Item (Join-Path $project 'src\archive.inc') (Join-Path $build 'src\archive.inc') -Force
Copy-Item (Join-Path $project 'src\editor.inc') (Join-Path $build 'src\editor.inc') -Force
Copy-Item (Join-Path $project 'src\config.inc') (Join-Path $build 'src\config.inc') -Force
Copy-Item (Join-Path $project 'src\text_cells.inc') (Join-Path $build 'src\text_cells.inc') -Force
Copy-Item (Join-Path $project 'src\menu.inc') (Join-Path $build 'src\menu.inc') -Force
Copy-Item (Join-Path $project 'src\batch.inc') (Join-Path $build 'src\batch.inc') -Force
Copy-Item (Join-Path $project 'src\rename.inc') (Join-Path $build 'src\rename.inc') -Force
Copy-Item (Join-Path $project 'src\screen_state.inc') (Join-Path $build 'src\screen_state.inc') -Force
Copy-Item (Join-Path $project 'src\sort.inc') (Join-Path $build 'src\sort.inc') -Force
Copy-Item (Join-Path $project 'src\path_input.inc') (Join-Path $build 'src\path_input.inc') -Force
Copy-Item (Join-Path $project 'src\directory_copy.inc') (Join-Path $build 'src\directory_copy.inc') -Force
Copy-Item (Join-Path $project 'src\directory_delete.inc') (Join-Path $build 'src\directory_delete.inc') -Force
Copy-Item (Join-Path $project 'src\viewer.inc') (Join-Path $build 'src\viewer.inc') -Force
Copy-Item (Join-Path $project 'build.ps1') (Join-Path $build 'build.ps1') -Force
& (Join-Path $build 'build.ps1') -Watcom $Watcom
Copy-Item (Join-Path $build 'MC98.EXE') (Join-Path $files 'MC98.EXE') -Force
$fdiArgs = @((Join-Path $project 'make-fdi.py'), $files, (Join-Path $project 'dist\mc98-test.fdi'), $CleanBios)
if (-not $BootImage) {
    $candidate = Join-Path $CleanBios 'tests\freedos-boot\freedos98-min.img'
    if (Test-Path $candidate) { $BootImage = $candidate }
}
if ($BootImage) {
    $fdiArgs += @('--boot-image', $BootImage)
    if (-not $NoAutoExec) { $fdiArgs += '--autoexec' }
}
& python @fdiArgs
if ($LASTEXITCODE -ne 0) { throw 'FDI creation failed' }
