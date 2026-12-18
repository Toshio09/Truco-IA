$ErrorActionPreference = "Stop"
Set-Location -LiteralPath $PSScriptRoot
Get-Command gcc -ErrorAction Stop | Out-Null
New-Item -ItemType Directory -Force build | Out-Null

$fontes = @(
    "src/cartas.c", "src/baralho.c", "src/regras.c",
    "src/pilha.c", "src/historico.c", "src/jogo.c"
)
$testes = @(
    "test_cartas", "test_baralho", "test_pilha",
    "test_historico", "test_regras", "test_jogo", "test_nucleo"
)

foreach ($teste in $testes) {
    $executavel = ".\build\$teste.exe"
    Write-Host "=== $teste ==="
    & gcc -std=c11 -Wall -Wextra -Wpedantic -Werror -DTRUCO_SEM_IA -Iinclude "tests/$teste.c" @fontes -o $executavel
    if ($LASTEXITCODE -ne 0) { throw "Falha de compilacao: $teste" }
    & $executavel
    if ($LASTEXITCODE -ne 0) { throw "Falha no teste: $teste" }
}
Write-Host "7 executaveis de testes aprovados."
