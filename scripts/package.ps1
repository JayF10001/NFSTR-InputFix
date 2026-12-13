$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$build = Join-Path $root 'build'

& (Join-Path $PSScriptRoot 'build.cmd')
if ($LASTEXITCODE -ne 0) { throw 'Build failed.' }
& (Join-Path $PSScriptRoot 'test.cmd')
if ($LASTEXITCODE -ne 0) { throw 'Tests failed.' }

$command = Select-String -LiteralPath (Join-Path $build 'CMakeCache.txt') -Pattern '^CMAKE_COMMAND:INTERNAL=(.+)$'
$cmake = $command.Matches[0].Groups[1].Value
& $cmake --build $build --target package
if ($LASTEXITCODE -ne 0) { throw 'Packaging failed.' }
