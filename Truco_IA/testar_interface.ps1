$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot
New-Item -ItemType Directory -Force build | Out-Null
$flags = @("-std=c11", "-Wall", "-Wextra", "-Wpedantic", "-Werror", "-Itests/raylib_fake", "-Iinclude")
$fontes = @("tests/test_interface_fluxo.c", "tests/raylib_fake/raylib_fake.c", "src/interface.c", "src/jogo.c", "src/inteligencia.c", "src/cartas.c", "src/baralho.c", "src/regras.c", "src/pilha.c", "src/historico.c")
& gcc @flags @fontes -o build/test_interface_fluxo.exe
if ($LASTEXITCODE -ne 0) { throw "Falha na compilacao do teste." }
& .\build\test_interface_fluxo.exe
if ($LASTEXITCODE -ne 0) { throw "Falha na execucao do teste." }
