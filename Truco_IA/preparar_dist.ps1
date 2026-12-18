param(
    [string]$RaylibInclude = "",
    [string]$RaylibLib = "",
    [string]$Destino = "dist/TrucoIA"
)
$ErrorActionPreference = "Stop"
Set-Location -LiteralPath $PSScriptRoot
if (Test-Path -LiteralPath $Destino) {
    throw "O destino ja existe. Use -Destino com uma nova pasta ou mova a distribuicao antiga."
}
# Nao reutilizar binario anterior em caso de falha de compilacao.
& .\compilar_jogo.ps1 -RaylibInclude "$RaylibInclude" -RaylibLib "$RaylibLib"
if (-not (Test-Path "bin/truco.exe" -PathType Leaf)) { throw "Executavel nao encontrado." }
foreach ($img in @("mesa.png","logotipo.png")) {
    if (-not (Test-Path "assets/images/$img" -PathType Leaf)) { throw "Recurso ausente: $img" }
}
$dest = New-Item -ItemType Directory -Path $Destino -Force
$root = $dest.FullName
New-Item -ItemType Directory -Path (Join-Path $root "assets/images") -Force | Out-Null
Copy-Item -LiteralPath "bin/truco.exe" -Destination $root
foreach ($img in @("mesa.png","logotipo.png")) {
    Copy-Item -LiteralPath "assets/images/$img" -Destination (Join-Path $root "assets/images")
}
@'
@echo off
cd /d "%~dp0"
truco.exe
'@ | Set-Content -LiteralPath (Join-Path $root "jogar.bat") -Encoding ASCII
Copy-Item -LiteralPath "docs/LEIA_EXECUCAO.txt" -Destination $root
$objdump = Get-Command objdump -ErrorAction SilentlyContinue
if ($objdump) {
    $saida = & objdump -p (Join-Path $root "truco.exe")
    if ($LASTEXITCODE -eq 0) {
        $deps = $saida | Select-String -Pattern "DLL Name:"
        $deps | ForEach-Object { $_.Line.Trim() } | Set-Content -LiteralPath (Join-Path $root "dependencias.txt") -Encoding UTF8
        $deps | ForEach-Object { Write-Host $_.Line.Trim() }
    } else {
        Write-Warning "Nao foi possivel consultar importacoes PE com objdump."
    }
} else {
    Write-Warning "objdump ausente: verifique as dependencias manualmente."
}
Write-Host "Distribuicao criada em: $root"
Write-Host "Ainda e obrigatorio validar em Windows e incluir apenas DLLs redistribuiveis necessarias, com licencas."
