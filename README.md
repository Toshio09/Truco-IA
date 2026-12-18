# Truco IA — Truco Paulista 2D

Projeto universitário de um jogo digital de Truco Paulista, desenvolvido em
**C11**, com a biblioteca gráfica **raylib** e inteligência artificial
baseada em heurísticas. O jogo é local e não necessita de conexão com a
internet durante as partidas.

Um jogador humano forma dupla com um bot estratégico e enfrenta dois
bots adversários (conservador e agressivo). Vence a dupla que alcança ou
ultrapassa 12 pontos.

## 1. Instalação e execução — Windows

### Opção A: executar a versão pronta (recomendada para jogar)

Se a versão executável estiver publicada na seção **Releases** deste
repositório:

1. Abra a seção Releases e selecione a versão desejada.
2. Em Assets, baixe o arquivo `TrucoIA_Windows.zip` (não o ZIP
   automático de código-fonte do GitHub).
3. Extraia **todo** o conteúdo do ZIP em uma pasta.
4. Abra a pasta extraída e clique duas vezes em `jogar.bat`.
5. No menu do jogo, clique em **JOGAR**.

Não é necessário instalar GCC, raylib ou Visual Studio Code para utilizar
uma distribuição já compilada que contenha todas as suas dependências
redistribuíveis. O sistema deve ser compatível com o executável e as DLLs.

Não mova apenas o executável: mantenha `assets/` e as DLLs fornecidas
junto de `truco.exe`. Se ainda não houver um pacote executável publicado,
utilize a opção B.

### Opção B: compilar a partir do código-fonte

#### Requisitos

- Windows compatível com a arquitetura do compilador e do jogo.
- GCC/MinGW-w64 com suporte a C11.
- raylib compatível com o compilador (cabeçalho e biblioteca).
- PowerShell.
- Git (opcional para baixar o código).
- Visual Studio Code (opcional para editar).

Caso já possua uma instalação funcional do GCC e da raylib, preserve-a e
avance para a obtenção do código. Não misture bibliotecas de instalações
ou arquiteturas diferentes.

#### Instalar o ambiente de desenvolvimento, se necessário

Uma alternativa para computadores Windows x64 é o [MSYS2](https://www.msys2.org/).

1. Instale o MSYS2 pelo site oficial.
2. Abra o terminal **MSYS2 UCRT64** pelo menu Iniciar.
3. Atualize os pacotes:

   ```bash
   pacman -Syu
   ```

   Se o atualizador solicitar fechar o terminal, reabra UCRT64 e execute
   o comando novamente até concluir a atualização.

4. Instale GCC e raylib no mesmo ambiente:

   ```bash
   pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-raylib
   ```

5. Abra um terminal PowerShell. Se o MSYS2 foi instalado no local padrão,
   disponibilize as ferramentas na sessão:

   ```powershell
   $env:Path = "C:\msys64\ucrt64\bin;$env:Path"
   gcc --version
   gcc -dumpmachine
   ```

   Caso tenha instalado o MSYS2 em outro diretório, ajuste o caminho antes
   de executar. Repita o ajuste em novas sessões, se necessário.

Esta é uma alternativa de instalação documentada pelo MSYS2; a
compatibilidade da versão instalada deve ser confirmada compilando e
testando o projeto. Referências: [pacote GCC](https://packages.msys2.org/packages/mingw-w64-ucrt-x86_64-gcc)
e [pacote raylib](https://packages.msys2.org/packages/mingw-w64-ucrt-x86_64-raylib).

#### Obter o código-fonte

Na página principal deste repositório, clique em **Code**, copie o endereço
HTTPS e execute o seguinte comando no local em que deseja salvar o projeto:

```powershell
git clone "URL_HTTPS_DO_REPOSITORIO"
```

Substitua o marcador pelo endereço copiado no GitHub e entre na pasta
criada. Como alternativa, utilize **Code > Download ZIP**, extraia a pasta
completa e abra-a.

No VS Code ou no PowerShell, certifique-se de estar na raiz do projeto
(a pasta que contém `src/`, `include/` e `compilar_jogo.ps1`).

#### Compilar e executar

Se a raylib já estiver disponível nos caminhos de busca do GCC:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\compilar_jogo.ps1
```

Caso seja necessário informar a instalação utilizada, substitua os
marcadores pelos diretórios reais do cabeçalho `raylib.h` e da biblioteca:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\compilar_jogo.ps1 -RaylibInclude "CAMINHO_INCLUDE" -RaylibLib "CAMINHO_LIB"
```

Por exemplo, na instalação padrão do MSYS2 UCRT64 descrita acima,
os diretórios são `C:\msys64\ucrt64\include` e
`C:\msys64\ucrt64\lib`. Não utilize esses caminhos se sua instalação for
diferente. O parâmetro Bypass vale para essa execução do PowerShell;
leia o script antes de executá-lo.

Verifique se a compilação terminou sem erros e gerou o arquivo novo:

```powershell
Get-Item .\bin\truco.exe
```

Ainda na raiz do projeto, inicie a aplicação:

```powershell
.\bin\truco.exe
```

O jogo utiliza caminhos relativos para carregar as imagens. Execute a
partir da raiz do código-fonte ou use a pasta de distribuição completa
com `jogar.bat`.

#### Erro: libraylib.dll não encontrada

O binário pode ter sido vinculado à versão dinâmica da raylib. No
terminal em que o compilador está configurado, procure a DLL:

```powershell
where.exe libraylib.dll
```

Se necessário, localize-a na instalação compatível com a compilação.
Para executar o binário fora do ambiente de desenvolvimento, coloque
a DLL correta ao lado de `truco.exe`, junto das demais dependências
redistribuíveis efetivamente exigidas.

Não baixe DLLs de sites desconhecidos. Utilize as bibliotecas da
distribuição do compilador/raylib e observe as respectivas licenças.

## 2. Como jogar

- Clique em **JOGAR** para iniciar.
- Quando for sua vez, selecione uma carta e confirme com um segundo
  clique sobre ela ou com o botão **JOGAR CARTA**.
- Utilize os botões **TRUCO**, **SEIS**, **NOVE** ou **DOZE** quando habilitados.
- Diante de uma aposta, escolha **ACEITAR**, **FUGIR** ou aumente a aposta
  quando permitido.
- Clique em **CONTINUAR** ao final da mão e em **NOVA PARTIDA** após o fim.

### Regras principais

- 40 cartas, quatro jogadores divididos em duas duplas e três cartas
  para cada jogador a cada mão.
- A vira determina o próximo valor, que é a manilha.
- Manilhas vencem cartas comuns; entre elas, paus > copas > espadas >
  ouros.
- Cada mão possui até três rodadas e começa valendo um ponto.
- As apostas podem subir para 3, 6, 9 e 12. Quando recusada, a dupla
  solicitante recebe o último valor aceito.
- Vence a partida a dupla que alcança ou ultrapassa 12 pontos.

## 3. Tecnologias e arquitetura

- C11 — implementação das regras, estruturas de dados e fluxo do jogo.
- raylib — interface gráfica, texturas, entrada do mouse e temporização.
- GCC/MinGW — compilação para Windows.
- PowerShell — automação de compilação, testes e distribuição.

| Módulo | Responsabilidade |
| --- | --- |
| `main.c` | Coordenação do programa e ciclo principal |
| `cartas.c` | Criação e representação das cartas |
| `baralho.c` | Embaralhamento, distribuição e vira |
| `regras.c` | Comparação, manilhas e resolução das mãos |
| `jogo.c` | Estado da partida, turnos, apostas e pontuação |
| `pilha.c` | TAD Pilha utilizado como monte de cartas |
| `historico.c` | Histórico das jogadas públicas |
| `inteligencia.c` | Tomada de decisão heurística dos bots |
| `interface.c` | Desenho e eventos gráficos |

Os bots utilizam somente suas próprias cartas e informações públicas,
com perfis conservador, estratégico e agressivo. Não há APIs externas,
modelos de aprendizado de máquina ou acesso às cartas ocultas dos
demais jogadores.

## 4. Testes

Na raiz do projeto, execute:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\testar_etapa6.ps1
```

A suíte verifica cartas, baralho, regras, pilha, histórico, IA, pontuação
e fluxo da interface utilizando uma raylib simulada nos testes gráficos.
Na versão de referência da Etapa 7, os 13 executáveis de teste foram
aprovados em Linux/GCC. Consulte `docs/regressao_etapa7.log` para os
resultados. Isso não substitui a execução real no Windows.

## 5. Estrutura do repositório

```text
src/                    Código-fonte C
include/                Cabeçalhos
assets/images/          Mesa e logotipo
tests/                  Testes automatizados
docs/                   Documentação acadêmica e técnica
compilar_jogo.ps1        Script de compilação
preparar_dist.ps1        Script de distribuição
compactar_dist.ps1       Script de compactação
testar_etapa6.ps1        Suíte de regressão
README.md               Este documento
```

As pastas `bin/`, `build/` e `dist/` são criadas durante a compilação,
testes e empacotamento. Elas não precisam ser versionadas no Git.

## 6. Gerar uma distribuição

Os mantenedores podem preparar um pacote executável após compilar e
validar o jogo no Windows:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\preparar_dist.ps1
```

Utilize os mesmos parâmetros da raylib, se necessários. Verifique
`dist/TrucoIA/dependencias.txt` e suas dependências transitivas, inclua
as DLLs redistribuíveis necessárias e as licenças, e teste `jogar.bat`
fora do VS Code.

Após a validação real, gere o ZIP:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\compactar_dist.ps1 -ValidacaoManualConcluida
```

O resultado esperado é `dist/TrucoIA_Windows.zip`. Publique-o como
arquivo de uma Release do GitHub somente depois dos testes.

## 7. Autoria e créditos

Projeto acadêmico desenvolvido com auxílio de inteligência artificial
generativa no planejamento, código, recursos visuais, depuração e
documentação. Os integrantes devem revisar, compreender e validar o
software.

- Integrantes: Toshio Braga e Eric Teranisi
- Disciplina: Aplicações de IA Generativa
- Instituição: Universidade Federal de São Carlos - Sorocaba

Biblioteca gráfica: [raylib](https://www.raylib.com/).
A redistribuição das bibliotecas e dos runtimes deve respeitar suas
licenças. A licença do código do projeto deve ser definida pelos
autores.
