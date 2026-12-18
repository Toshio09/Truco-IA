$ErrorActionPreference = "Stop"
Set-Location -LiteralPath $PSScriptRoot
Get-Command gcc -ErrorAction Stop | Out-Null
New-Item -ItemType Directory -Force build | Out-Null

$nucleo = @("src/cartas.c","src/baralho.c","src/regras.c","src/pilha.c","src/historico.c","src/jogo.c")
$testesNucleo = @("test_cartas","test_baralho","test_regras","test_pilha","test_historico","test_jogo","test_nucleo")
$testesIA = @("test_inteligencia","test_ia_etapa4","simular_ia")
foreach ($teste in $testesNucleo) {
    $exe = ".\build\$teste.exe"
    Write-Host "=== $teste (nucleo independente) ==="
    & gcc -std=c11 -Wall -Wextra -Wpedantic -Werror -DTRUCO_SEM_IA -Iinclude "tests/$teste.c" @nucleo -o $exe
    if ($LASTEXITCODE -ne 0) { throw "Falha de compilacao: $teste" }
    & $exe
    if ($LASTEXITCODE -ne 0) { throw "Falha no teste: $teste" }
}
foreach ($teste in $testesIA) {
    $exe = ".\build\$teste.exe"
    Write-Host "=== $teste (com IA) ==="
    & gcc -std=c11 -Wall -Wextra -Wpedantic -Werror -O2 -Iinclude "tests/$teste.c" @nucleo "src/inteligencia.c" -o $exe
    if ($LASTEXITCODE -ne 0) { throw "Falha de compilacao: $teste" }
    & $exe
    if ($LASTEXITCODE -ne 0) { throw "Falha no teste: $teste" }
}
Write-Host "10 executaveis de teste aprovados."
