<div align="center">

<img src="docs/media/icon.png" alt="Ícone do Captura" width="96">

# Captura

**Prints rápidos para Windows: aperte Print Screen, escolha a área e pronto.**<br>
C++20 · WinUI 3 · Direct2D · DirectComposition

[![Última versão](https://img.shields.io/github/v/release/trupper9/Captura?label=vers%C3%A3o&color=2563eb)](https://github.com/trupper9/Captura/releases/latest)
[![Build](https://github.com/trupper9/Captura/actions/workflows/release.yml/badge.svg)](https://github.com/trupper9/Captura/actions/workflows/release.yml)
![Windows 10/11](https://img.shields.io/badge/Windows-10%20%7C%2011-0078D4)
![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C)

[**⬇ Baixar o instalador**](https://github.com/trupper9/Captura/releases/latest/download/CapturaApp-win-Setup.exe)
&nbsp;·&nbsp;
[Todas as versões](https://github.com/trupper9/Captura/releases)

<br>

<img src="docs/media/hero.svg" alt="A tela escurece, uma área é selecionada e a miniatura emoldurada voa até o canto inferior direito" width="860">

</div>

---

## ✨ O que ele faz

<table>
<tr>
<td width="50%" valign="top">

### 🖱️ Selecione e solte
Print Screen congela todos os monitores. Arraste para escolher a área; o tamanho em pixels aparece
ao lado. **Esc** ou o botão direito cancelam.

</td>
<td width="50%" valign="top">

### 📋 Já está copiado
Ao soltar o mouse, o print já está na área de transferência. É só colar com **Ctrl+V** em qualquer
programa.

</td>
</tr>
<tr>
<td valign="top">

### 🖼️ Miniatura no canto
A imagem voa até o canto inferior direito, com moldura e sombra, e fica ali pelos segundos que você
escolher. Passe o mouse em cima e ela espera.

</td>
<td valign="top">

### 🧲 Arraste para onde quiser
Arraste a miniatura para o Discord, o navegador, o Word ou uma pasta: ela vai como arquivo PNG. Um
clique abre a imagem.

</td>
</tr>
<tr>
<td valign="top">

### 🎬 20 animações
10 jeitos de entrar e 10 de sair, ou um sorteio a cada print. O botão **Testar** mostra cada uma na
hora.

</td>
<td valign="top">

### ⚡ Leve de verdade
Tudo é composto pela placa de vídeo. Mover o mouse não copia nenhum pixel e as animações acompanham a
taxa do seu monitor.

</td>
</tr>
</table>

## 🚀 Começando

1. Baixe e abra o [**CapturaApp-win-Setup.exe**](https://github.com/trupper9/Captura/releases/latest/download/CapturaApp-win-Setup.exe). Ele instala em segundos, sem pedir
   administrador, cria o atalho no menu Iniciar e abre o Captura na bandeja, perto do relógio.
2. Aperte **Print Screen** (ou **Ctrl + Alt + S**) e arraste sobre a área que quer capturar.
3. Cole onde quiser, ou arraste a miniatura do canto.

> [!TIP]
> Nas **Configurações** (botão direito no ícone da bandeja, ou abrindo o Captura de novo) dá para
> marcar **Iniciar com o Windows**.

A versão instalada **se atualiza sozinha**: ao abrir e a cada 6 horas o Captura procura uma versão nova no
GitHub e avisa com um balão na bandeja. Um clique no aviso (ou em **Configurações → Atualizações**) baixa
só o que mudou e reinicia o Captura na versão nova.

Prefere sem instalar? Use o [**CapturaApp-win-Portable.zip**](https://github.com/trupper9/Captura/releases/latest/download/CapturaApp-win-Portable.zip):
extraia numa pasta e abra o `Captura.exe`. Para desinstalar, use **Configurações do Windows →
Aplicativos → Aplicativos instalados → Captura**; as suas configurações e capturas salvas ficam.

## ⌨️ Atalhos

| Ação | Como |
|---|---|
| Capturar | **Print Screen**, **Ctrl + Alt + S** (configurável) ou clique no ícone da bandeja |
| Cancelar a seleção | **Esc** ou botão direito |
| Abrir a imagem | Clique na miniatura |
| Levar para outro programa | Arraste a miniatura |
| Dispensar a miniatura | Botão direito nela |
| Configurações | Botão direito no ícone da bandeja, ou abra o Captura de novo |
| Sair | Botão direito no ícone da bandeja → Sair |

**Win + Print Screen** e **Alt + Print Screen** continuam com o Windows.

## 🎬 Animações

<table>
<tr>
<th>Entrada</th>
<th>Saída</th>
</tr>
<tr>
<td valign="top">

- **Voo suave**: sai rápido e chega devagar
- **Mola**: o tamanho passa do ponto e volta
- **Arco**: faz uma curva no caminho
- **Encolher e deslizar**: diminui no lugar e desliza
- **Rodopio**: uma volta inteira no voo
- **Foto jogada**: inclina e assenta balançando
- **Salto**: sobe e cai no canto
- **Quique**: chega e quica três vezes
- **Surgir no canto**: aparece crescendo
- **Virar carta**: vira no meio do caminho

</td>
<td valign="top">

- **Deslizar para a direita**: recua e dispara
- **Desvanecer**: some aos poucos
- **Encolher**: incha de leve e some
- **Cair**: cai girando pela borda de baixo
- **Subir**: recua e sobe pela borda de cima
- **Deslizar para baixo**: desce pela borda
- **Rodopio**: gira enquanto encolhe
- **Estourar**: incha e estoura
- **Virar carta**: vira de lado e desaparece
- **Arremessar**: jogada para cima, girando

</td>
</tr>
</table>

## ⚙️ Configurações

| Opção | Padrão |
|---|---|
| Atalho | Ctrl + Alt + S |
| Usar a tecla Print Screen | ligado |
| Segundos da miniatura no canto | 5 |
| Animação de entrada e de saída | Voo suave · Deslizar para a direita |
| Salvar cada captura numa pasta | ligado, em `Imagens\Captura` |
| Iniciar com o Windows | desligado |
| Tema | o mesmo do Windows (claro ou escuro) |
| Vidro acrílico e opacidade do fundo | ligado, 30% |
| Procurar atualizações sozinho | ligado |

A janela de Configurações é em WinUI 3, no mesmo estilo do Downloader: vidro acrílico, menu lateral e
cartões. O atalho é gravado pressionando a combinação, e pode usar a tecla **Win**. As configurações
ficam em `%APPDATA%\Captura\settings.ini`.

## 🧩 Conflitos com a tecla Print Screen

O Windows não informa qual programa registrou um atalho, então o Captura verifica o que dá para
verificar:

- **Recorte do Windows**: se a opção *"Usar a tecla Print Screen para abrir a captura de tela"* estiver
  ligada, as Configurações mostram um botão que abre direto a tela do Windows onde ela se desliga.
  Mesmo ligada, o Captura recebe a tecla primeiro.
- **Outros apps de captura** (Lightshot, ShareX, Greenshot, Snagit, PicPick, Flameshot, Gyazo): se
  algum estiver aberto, o Captura avisa ao iniciar, porque ele pode pegar a tecla antes.
- **Atalho ocupado**: ao salvar as Configurações, o atalho escolhido é testado na hora.

## 🛠️ Compilando

Precisa do **Visual Studio 2022 ou 2026** com a carga de trabalho *Desenvolvimento para desktop com C++*.
Abra o `Captura.sln` no Visual Studio ou compile pelo terminal:

```powershell
pwsh scripts/build.ps1 -Test
```

O executável fica em `bin\x64\Release\Captura.exe`. O build usa `/W4 /WX` (nenhum aviso é aceito) e as
proteções `/sdl`, `/guard:cf`, CET, ASLR e DEP. Para rodar os testes com AddressSanitizer:

```powershell
pwsh scripts/build.ps1 -Configuration Debug -Sanitize -Test
```

O CI também confere as regras de código antes de compilar (nenhum `else` nem ternário, e linhas em
branco entre os blocos):

```powershell
python scripts/style/no_else.py src tests
python scripts/style/spacing.py --check src tests
```

<details>
<summary><b>Como o código está organizado</b></summary>

<br>

| Pasta | O que tem |
|---|---|
| `src/Core` | Biblioteca testável: animações, captura e recorte da tela, PNG, área de transferência, GPU, configurações |
| `src/App` | O aplicativo: bandeja, atalhos, seleção, miniatura e a janela de configurações em WinUI 3 |
| `tests` | Testes de unidade, que também rodam com AddressSanitizer |
| `build/Cpp.props` | Flags de compilação comuns aos projetos |
| `third_party/velopack` | Biblioteca do instalador e das atualizações ([Velopack](https://velopack.io), licença MIT) |

As animações são dados: cada uma é uma receita de trilhas (posição, escala, giro e transparência) em
`src/Core/PopupMotion.cpp`, executada pelo compositor do Windows.

</details>

## 📦 Versões

Cada push na `main` compila e roda os testes. Quando os commits pedem uma versão nova
([Conventional Commits](https://www.conventionalcommits.org/pt-br/)), o GitHub Actions cria a tag e
publica o release sozinho:

| Commit | Versão |
|---|---|
| `feat: ...` | 1.**1**.0 |
| `fix: ...`, `perf: ...`, `refactor: ...` | 1.0.**1** |
| `feat!: ...` ou `BREAKING CHANGE` | **2**.0.0 |

Cada release traz o instalador (`CapturaApp-win-Setup.exe`), a versão portátil
(`CapturaApp-win-Portable.zip`), os pacotes de atualização e o `SHA256SUMS.txt` para conferir os
arquivos. O instalador é gerado pelo [Velopack](https://velopack.io).
