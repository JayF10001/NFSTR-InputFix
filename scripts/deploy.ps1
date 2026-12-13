param(
    [string]$GameDirectory = $env:NFSTR_GAME_DIR
)

$ErrorActionPreference = 'Stop'
if ([string]::IsNullOrWhiteSpace($GameDirectory)) {
    throw 'Pass -GameDirectory or set NFSTR_GAME_DIR to the game installation folder.'
}
$root = Split-Path -Parent $PSScriptRoot
$bin = Join-Path $root 'build\bin'
$game = (Resolve-Path -LiteralPath $GameDirectory).Path
$plugins = Join-Path $game 'plugins'
$files = @('NFSTR_input.asi', 'NFSTR_input.MinHook-LICENSE.txt')

if (!(Test-Path -LiteralPath (Join-Path $game 'Need For Speed The Run.exe') -PathType Leaf)) {
    throw "Game EXE not found in $game"
}
if (Get-Process -Name 'Need For Speed The Run' -ErrorAction SilentlyContinue) {
    throw 'Exit the game before deploying.'
}
foreach ($file in $files) {
    if (!(Test-Path -LiteralPath (Join-Path $bin $file) -PathType Leaf)) {
        throw "Missing $file. Run scripts\build.cmd first."
    }
}

New-Item -ItemType Directory -Path $plugins -Force | Out-Null
$backup = Join-Path $root ('research\runtime\deploy-backups\' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
foreach ($file in $files) {
    $installed = Join-Path $plugins $file
    if (Test-Path -LiteralPath $installed -PathType Leaf) {
        if (!(Test-Path -LiteralPath $backup)) { New-Item -ItemType Directory -Path $backup | Out-Null }
        Copy-Item -LiteralPath $installed -Destination $backup
    }
}
if (Test-Path -LiteralPath $backup) { Write-Output "Backup: $backup" }

foreach ($file in $files) {
    $from = Join-Path $bin $file
    $to = Join-Path $plugins $file
    Copy-Item -LiteralPath $from -Destination $to -Force
    $hash = Get-FileHash -LiteralPath $to
    if ($hash.Hash -ne (Get-FileHash -LiteralPath $from).Hash) { throw "Copy verification failed for $to" }
    $hash
}
