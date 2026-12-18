param(
    [string]$Pasta = "dist/TrucoIA",
    [string]$Saida = "dist/TrucoIA_Windows.zip",
    [switch]$ValidacaoManualConcluida
)
$ErrorActionPreference = "Stop"
Set-Location -LiteralPath $PSScriptRoot
if (-not $ValidacaoManualConcluida) {
    throw "Valide o executavel real, as dependencias e os recursos em Windows antes de confirmar a compactacao."
}
if (-not (Test-Path -LiteralPath $Pasta -PathType Container)) {
    throw "Pasta de distribuicao inexistente: $Pasta"
}
$root = (Resolve-Path -LiteralPath $Pasta).Path
foreach ($arquivo in @("truco.exe","jogar.bat","LEIA_EXECUCAO.txt","dependencias.txt","assets/images/mesa.png","assets/images/logotipo.png")) {
    $p = Join-Path $root $arquivo
    if (-not (Test-Path -LiteralPath $p -PathType Leaf)) { throw "Arquivo necessario ausente: $arquivo" }
    if ((Get-Item -LiteralPath $p).Length -eq 0) { throw "Arquivo vazio: $arquivo" }
}
$exe = Join-Path $root "truco.exe"
$stream = [System.IO.File]::OpenRead($exe)
try {
    if ($stream.Length -lt 64 -or $stream.ReadByte() -ne 77 -or $stream.ReadByte() -ne 90) {
        throw "truco.exe nao possui cabecalho MZ esperado."
    }
} finally { $stream.Dispose() }
$temporarios = Get-ChildItem -LiteralPath $root -Recurse -File -Force |
    Where-Object { $_.Extension -in @(".c",".h",".o",".obj",".pdb",".tmp",".ilk",".a",".lib") }
if ($temporarios) { throw "A pasta de distribuicao contem fontes, bibliotecas de link ou temporarios." }
if (Test-Path -LiteralPath $Saida) { throw "O ZIP ja existe; renomeie ou escolha outra saida." }
$destinoAbsoluto = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Saida)
if ($destinoAbsoluto.StartsWith($root + [System.IO.Path]::DirectorySeparatorChar, [System.StringComparison]::OrdinalIgnoreCase)) {
    throw "A saida deve ficar fora da pasta que sera compactada."
}
if (-not $Saida.EndsWith(".zip", [System.StringComparison]::OrdinalIgnoreCase)) {
    throw "A saida deve terminar em .zip."
}
Compress-Archive -LiteralPath $root -DestinationPath $Saida
if (-not (Test-Path -LiteralPath $Saida -PathType Leaf)) { throw "ZIP nao gerado." }
Write-Host "ZIP criado: $Saida. Extraia em uma nova pasta e teste jogar.bat antes de entregar."
