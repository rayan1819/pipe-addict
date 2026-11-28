param([switch]$Run, [switch]$Test)
$ErrorActionPreference = 'Stop'
Set-Location -LiteralPath $PSScriptRoot
$compiler = if ($env:PIPE_CC) { $env:PIPE_CC } elseif (Test-Path -LiteralPath 'C:/msys64/ucrt64/bin/gcc.exe') { 'C:/msys64/ucrt64/bin/gcc.exe' } else { (Get-Command gcc -ErrorAction Stop).Source }
$compilerDir = Split-Path -Parent $compiler
$env:PATH = "$compilerDir;$env:PATH"
New-Item -ItemType Directory -Force -Path 'bin' | Out-Null
if ($Test) {
    & $compiler -std=c11 -Wall -Wextra -Wpedantic -O2 -Isrc tests/test_game.c src/game.c -static -o bin/test_game.exe
    if ($LASTEXITCODE -ne 0) { throw 'La compilation des tests a echoue.' }
    & './bin/test_game.exe'
    if ($LASTEXITCODE -ne 0) { throw 'Un test du moteur a echoue.' }
    & $compiler -std=c11 -Wall -Wextra -Wpedantic -O2 -Isrc tests/test_story.c src/story.c src/game.c -static -o bin/test_story.exe
    if ($LASTEXITCODE -ne 0) { throw 'La compilation des tests de progression a echoue.' }
    & './bin/test_story.exe'
    if ($LASTEXITCODE -ne 0) { throw 'Un test de progression a echoue.' }
}
if (-not (Test-Path -LiteralPath 'bin/glfw3.dll')) { Copy-Item -LiteralPath 'vendor/bin/glfw3.dll' -Destination 'bin/glfw3.dll' }
& $compiler -std=c11 -Wall -Wextra -Wpedantic -O2 -g -Isrc -Ivendor/include src/main.c src/game.c src/story.c src/visuals.c -Lvendor/lib -l:libraylib.a -l:libglfw3.dll.a -lopengl32 -lgdi32 -lwinmm -static -o bin/PipeAddict.exe
if ($LASTEXITCODE -ne 0) { throw 'La compilation du jeu a echoue.' }
Write-Host 'Compilation terminee : bin/PipeAddict.exe' -ForegroundColor Cyan
if ($Run) { & './bin/PipeAddict.exe' }
