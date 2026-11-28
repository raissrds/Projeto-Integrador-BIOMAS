# BIOMAS: Desafio Selvagem

Jogo educativo de plataforma desenvolvido em linguagem C com a biblioteca Allegro 5 para o Projeto Integrador do Bacharelado em Ciência da Computação.

O jogador explora quatro biomas brasileiros — Amazônia, Caatinga, Cerrado e Pantanal —, coleta moedas, supera obstáculos e responde a perguntas sobre cada bioma.

## Grupo Varsóvia

- Anna Luiza Rodrigues de Oliveira
- Raissa Rodrigues de Sousa

**Instituição:** Centro Universitário Senac — Campus Santo Amaro  
**Curso:** Bacharelado em Ciência da Computação  
**Semestre:** 2º semestre  
**Professor:** Thiago Ribeiro Claro

## Como jogar

1. Selecione **Jogar** no menu inicial.
2. Leia o card informativo do bioma e inicie a exploração.
3. Percorra o cenário e colete as 26 moedas da fase.
4. Responda à pergunta para avançar ao próximo bioma.

Na primeira resposta incorreta, é necessário revisar o conteúdo. Um segundo erro reinicia a fase atual.

Após concluir os quatro biomas, a tela final apresenta o total de moedas e permite voltar ao menu ou sair.

### Controles

| Ação | Comando |
|---|---|
| Mover para a esquerda | Seta para a esquerda |
| Mover para a direita | Seta para a direita |
| Pular | Seta para cima |
| Selecionar botões e respostas | Clique com o mouse |
| Alternar tela cheia | F11 |

## Requisitos

- Compilador GCC.
- Biblioteca Allegro 5 com os módulos de imagens, fontes, primitivas, áudio e codecs de áudio.

As bibliotecas do Allegro não estão incluídas neste repositório. Elas devem estar instaladas no computador utilizado para compilar e executar o jogo.

## Baixar o projeto

Baixe a branch `main`:

https://github.com/raissrds/Projeto-Integrador-BIOMAS/archive/refs/heads/main.zip

Extraia completamente o ZIP antes de compilar.

**Abra o terminal na pasta que contém o arquivo `main.c`.** Dependendo da extração, essa pasta pode estar dentro de outra pasta com o mesmo nome.

Mantenha as pastas de imagens e sons na estrutura original do projeto.

## Preparar o ambiente no Windows

Uma opção é utilizar o MSYS2 com o ambiente UCRT64.

No terminal **MSYS2 UCRT64**, instale o compilador, o Allegro e o pkg-config:

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-allegro mingw-w64-ucrt-x86_64-pkgconf
```

## Compilar e executar

### Opção 1 — PowerShell do VS Code

Os comandos abaixo consideram o MSYS2 instalado em `C:\msys64`.

Abra o terminal na pasta que contém o `main.c` e execute:

```powershell
$env:Path = "C:\msys64\ucrt64\bin;$env:Path"

gcc main.c fase.c menu.c movimento.c moedas.c cards.c perguntas.c transicao.c -o biomas.exe -IC:/msys64/ucrt64/include -LC:/msys64/ucrt64/lib -lallegro_image -lallegro_font -lallegro_primitives -lallegro_acodec -lallegro_audio -lallegro -lm

if ($LASTEXITCODE -eq 0) {
    .\biomas.exe
}
```

Caso o MSYS2 esteja instalado em outro local, ajuste os caminhos do comando.

### Opção 2 — Terminal MSYS2 UCRT64

Dentro da pasta que contém o `main.c`, execute:

```bash
gcc main.c fase.c menu.c movimento.c moedas.c cards.c perguntas.c transicao.c -o biomas.exe $(pkg-config --cflags --libs allegro-5 allegro_image-5 allegro_font-5 allegro_primitives-5 allegro_acodec-5 allegro_audio-5) -lm && ./biomas.exe
```

A compilação pelo terminal não depende da configuração do atalho `Ctrl + Shift + B` do VS Code.

## Organização do código

| Arquivos | Responsabilidade |
|---|---|
| `main.c` | Fluxo principal e navegação entre telas |
| `menu.c` e `menu.h` | Menu inicial e instruções |
| `fase.c` e `fase.h` | Configuração, atualização e desenho dos biomas |
| `movimento.c` e `movimento.h` | Movimentação, saltos e colisões |
| `moedas.c` e `moedas.h` | Coleta de moedas e efeito sonoro |
| `cards.c` e `cards.h` | Cards informativos |
| `perguntas.c` e `perguntas.h` | Perguntas, respostas e revisão |
| `transicao.c` e `transicao.h` | Transições entre os biomas |

Os recursos visuais foram criados e ajustados com apoio de inteligência artificial.

## Problemas comuns

### `main.c: No such file or directory`

O terminal está aberto em uma pasta diferente daquela que contém o código. Entre na pasta em que está o `main.c` e execute novamente o comando.

### Cabeçalhos ou bibliotecas do Allegro não encontrados

Confira se o Allegro foi instalado no ambiente UCRT64 e se os caminhos utilizados correspondem à instalação do MSYS2.

### DLL não encontrada ao abrir o jogo

Execute o jogo pelo terminal MSYS2 UCRT64 ou configure o PATH no PowerShell conforme o comando apresentado acima.

### Erro ao carregar imagens ou sons

Execute o jogo a partir da pasta do projeto e mantenha os nomes e a organização dos arquivos de recursos.

## Repositório

https://github.com/raissrds/Projeto-Integrador-BIOMAS

A versão integrada para entrega está na branch `main`.
