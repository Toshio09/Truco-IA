param(
    [string]$RaylibInclude = "",
    [string]$RaylibLib = "",
    [switch]$Executar
)
$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot
Get-Command gcc -ErrorAction Stop | Out-Null
New-Item -ItemType Directory -Force bin, build | Out-Null
$flags = @("-std=c11", "-Wall", "-Wextra", "-Wpedantic", "-Werror", "-g", "-Iinclude")
if ($RaylibInclude) {
    if (-not (Test-Path (Join-Path $RaylibInclude "raylib.h"))) { throw "raylib.h nao encontrado em RaylibInclude." }
    $flags += "-I$RaylibInclude"
}
if ($RaylibLib) {
    if (-not (Test-Path $RaylibLib -PathType Container)) { throw "Diretorio RaylibLib inexistente." }
    $flags += "-L$RaylibLib"
}
$fontes = @("src/main.c", "src/interface.c", "src/jogo.c", "src/inteligencia.c", "src/cartas.c", "src/baralho.c", "src/regras.c", "src/pilha.c", "src/historico.c")
& gcc @flags @fontes -o build/truco_novo.exe -lraylib -lopengl32 -lgdi32 -lwinmm
if ($LASTEXITCODE -ne 0) { throw "Compilacao falhou; o executavel anterior nao foi substituido." }
Move-Item -Force build/truco_novo.exe bin/truco.exe
Write-Host "Compilado: bin/truco.exe"
if ($Executar) { & .\bin\truco.exe }
