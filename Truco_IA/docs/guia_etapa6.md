# Passo a passo — Etapa 6

1. Faça backup do seu projeto atual.
2. Extraia o ZIP em outra pasta. Confira o relatório técnico.
3. Substitua src/interface.c. Não cole uma segunda implementação abaixo da
   antiga. Nenhum .h ou outro .c precisa mudar se a Etapa 5 foi aplicada.
4. Copie tests/test_estabilidade.c e tests/test_regressao_interface.c.
   Preserve os testes anteriores e tests/raylib_fake/. Se faltarem,
   copie os arquivos de testes correspondentes do pacote.
5. Copie testar_etapa6.ps1, preparar_dist.ps1 e docs/LEIA_EXECUCAO.txt.
   Mantenha/teste compilar_jogo.ps1, testar_ia.ps1, testar_interface.ps1
   e os recursos da Etapa 2. Os scripts .sh são para Linux.
6. Abra VS Code na raiz, terminal PowerShell.
```powershell
gcc --version
powershell -ExecutionPolicy Bypass -File .\testar_etapa6.ps1
```
   Esperado: Todos os 13 executaveis de teste passaram.
   Opcionalmente, se MinGW fornecer ASan/UBSan:
```powershell
powershell -ExecutionPolicy Bypass -File .\testar_etapa6.ps1 -Sanitizar
```
   Falha de biblioteca de sanitizador no MinGW não prova falha do jogo:
   registrar e executar os testes normais. Não desative avisos.
7. Compile a aplicação real (sem tests e sem TRUCO_SEM_IA):
```powershell
powershell -ExecutionPolicy Bypass -File .\compilar_jogo.ps1
```
   Se raylib.h ou libraylib.a não forem encontrados, informe caminhos reais:
```powershell
$inc = Read-Host "Pasta que contem raylib.h"
$lib = Read-Host "Pasta que contem libraylib.a"
powershell -ExecutionPolicy Bypass -File .\compilar_jogo.ps1 -RaylibInclude "$inc" -RaylibLib "$lib"
```
   Não execute um binário antigo se a compilação falhou.
   Comando manual quando raylib já estiver configurada:
```powershell
New-Item -ItemType Directory -Force bin | Out-Null
gcc -std=c11 -Wall -Wextra -Wpedantic -Werror -g -Iinclude src/main.c src/interface.c src/jogo.c src/inteligencia.c src/cartas.c src/baralho.c src/regras.c src/pilha.c src/historico.c -o bin/truco.exe -lraylib -lopengl32 -lgdi32 -lwinmm
if ($LASTEXITCODE -eq 0) { .\bin\truco.exe }
```
8. Execute apenas após compilação bem sucedida: .\bin\truco.exe.
   Faça os testes manuais em checklist_windows.md. Durante a partida use
   apenas mouse e opções do jogo.
9. Gere distribuição depois da validação gráfica:
```powershell
powershell -ExecutionPolicy Bypass -File .\preparar_dist.ps1
```
   Se a raylib não estiver nos caminhos padrão:
```powershell
powershell -ExecutionPolicy Bypass -File .\preparar_dist.ps1 -RaylibInclude "$inc" -RaylibLib "$lib"
```
   O destino dist/TrucoIA precisa ser novo. Para outra versão, informe
   -Destino "dist/TrucoIA_v2" (se não existir). O script não sobrescreve
   uma pasta de distribuição anterior. Se alguma cópia falhar, descarte
   apenas a distribuição incompleta após conferir o erro.
10. Examine dist/TrucoIA/dependencias.txt (se objdump presente), siga
    LEIA_EXECUCAO.txt e copie apenas dependências necessárias e permitidas,
    com licenças. Se faltar objdump use o da mesma instalação MinGW.
    Confirme arquitetura compatível, sem depender de PATH de desenvolvimento.
    Abra jogar.bat em um segundo Windows compatível, preferencialmente sem
    ferramentas de desenvolvimento no PATH. Registre os resultados e só
    então compactar/entregar a distribuição. O projeto-fonte fica separado.

Todos os testes em Linux passaram; raylib real, MinGW e PowerShell não
estão instalados aqui. Este roteiro encerra a pendência somente quando
confirmado no computador do grupo.
