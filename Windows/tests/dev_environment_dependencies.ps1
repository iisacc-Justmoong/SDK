$ErrorActionPreference = 'Stop'
$windowsRoot = Split-Path $PSScriptRoot -Parent
$buildRoot = Join-Path $windowsRoot 'build'
New-Item -ItemType Directory -Force -Path $buildRoot | Out-Null
$buildRoot = (Resolve-Path -LiteralPath $buildRoot).Path
$fixture = Join-Path $buildRoot ('devshell-dependencies-' + [guid]::NewGuid().ToString('N'))
$source = Join-Path $fixture 'source'
$output = Join-Path $fixture 'build'
New-Item -ItemType Directory -Path $source | Out-Null
[IO.File]::WriteAllText((Join-Path $source 'CMakeLists.txt'), "cmake_minimum_required(VERSION 3.24)`nproject(devshell_deps LANGUAGES CXX)`nadd_executable(devshell_deps main.cpp)`n", [Text.Encoding]::ASCII)
[IO.File]::WriteAllText((Join-Path $source 'main.cpp'), "#include `"value.h`"`nint main() { return value(); }`n", [Text.Encoding]::ASCII)
[IO.File]::WriteAllText((Join-Path $source 'value.h'), "inline int value() { return 0; }`n", [Text.Encoding]::ASCII)

. (Join-Path $windowsRoot 'Enter-DevEnvironment.ps1')
& cmake -S $source -B $output -G Ninja -DCMAKE_BUILD_TYPE=Release
if ($LASTEXITCODE -ne 0) { throw 'Fixture configuration failed' }
& cmake --build $output --parallel 2
if ($LASTEXITCODE -ne 0) { throw 'Fixture build failed' }
$dependencies = (& ninja -C $output -t deps 'CMakeFiles/devshell_deps.dir/main.cpp.obj') -join "`n"
if ($LASTEXITCODE -ne 0 -or $dependencies -notmatch 'value\.h') { throw 'Ninja did not record the source header' }
[IO.File]::WriteAllText((Join-Path $source 'value.h'), "inline int value() { return 7; }`n", [Text.Encoding]::ASCII)
& cmake --build $output --parallel 2
if ($LASTEXITCODE -ne 0) { throw 'Header change rebuild failed' }
& (Join-Path $output 'devshell_deps.exe')
if ($LASTEXITCODE -ne 7) { throw 'The header change did not reach the executable' }

$resolvedFixture = (Resolve-Path -LiteralPath $fixture).Path
if ([IO.Path]::GetDirectoryName($resolvedFixture) -ne $buildRoot -or
    -not [IO.Path]::GetFileName($resolvedFixture).StartsWith('devshell-dependencies-')) {
    throw 'Refusing to remove a fixture outside the intended build directory'
}
Remove-Item -LiteralPath $resolvedFixture -Recurse -Force
Write-Host 'Localized MSVC dependency recording and header rebuild passed.'
