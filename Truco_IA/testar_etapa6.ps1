param([switch]$Sanitizar)
$ErrorActionPreference = "Stop"
Set-Location -LiteralPath $PSScriptRoot
Get-Command gcc -ErrorAction Stop | Out-Null
& .\testar_ia.ps1
& .\testar_interface.ps1
$nucleo = @("src/jogo.c","src/inteligencia.c","src/cartas.c","src/baralho.c","src/regras.c","src/pilha.c","src/historico.c")
$flags = @("-std=c11","-Wall","-Wextra","-Wpedantic","-Werror","-g","-O2")
function Testar([string]$nome, [string[]]$fontes, [string[]]$opcoes) {
    $exe = ".\build\$nome.exe"
    & gcc @flags @opcoes @fontes -o $exe
    if ($LASTEXITCODE -ne 0) { throw "Falha na compilacao: $nome" }
    & $exe
    if ($LASTEXITCODE -ne 0) { throw "Falha no teste: $nome" }
}
$fontesEst = @("tests/test_estabilidade.c") + $nucleo
$fontesUI = @("tests/test_regressao_interface.c","tests/raylib_fake/raylib_fake.c","src/interface.c") + $nucleo
Testar "test_estabilidade" $fontesEst @("-Iinclude")
Testar "test_regressao_interface" $fontesUI @("-Itests/raylib_fake","-Iinclude")
Write-Host "Todos os 13 executaveis de teste passaram."
if ($Sanitizar) {
    $san = @("-O1","-fsanitize=address,undefined","-fno-omit-frame-pointer")
    Write-Host "Verificando disponibilidade dos sanitizadores do GCC."
    Testar "test_estabilidade_san" $fontesEst (@("-Iinclude") + $san)
    Testar "test_regressao_interface_san" $fontesUI (@("-Itests/raylib_fake","-Iinclude") + $san)
    Write-Host "Testes adicionais de sanitizadores concluidos."
}
