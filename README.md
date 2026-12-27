<div align="center">

# CursorMotion

**Dê movimento ao seu mouse.**

A sensação de um monitor 240 Hz no seu mouse, com o monitor que você já tem.

[![Baixar para Windows](https://img.shields.io/badge/Baixar_para_Windows-5470EB?style=for-the-badge)](https://github.com/jaguarcrazy/CursorMotion/releases/latest/download/CursorMotion.zip)

Windows 10 e 11 · 64 bits · Gratuito · Código aberto

<img src="docs/apresentacao.webp" width="100%" alt="Apresentação: abrir o CursorMotion, ajustar a intensidade e a duração do rastro, esconder o cursor em movimentos rápidos, fechar a janela para a bandeja e mover o mouse com sensação de 240 Hz">

<sub><a href="https://github.com/jaguarcrazy/CursorMotion/raw/main/docs/apresentacao.mp4">Baixar o vídeo em Full HD, 60 quadros por segundo</a></sub>

</div>

## Veja a diferença

Em uma tela comum, o cursor pula de um ponto a outro quando você mexe o mouse rápido. O CursorMotion preenche esses saltos com um desfoque curto, e o movimento parece contínuo, como em um monitor de 240 Hz.

<div align="center">

<img src="docs/comparacao.webp" width="100%" alt="Comparação lado a lado do mesmo movimento do cursor, sem e com o rastro do CursorMotion">

<sub>Simulação com intensidade de 50% e rastro de 29 ms · <a href="https://github.com/jaguarcrazy/CursorMotion/raw/main/docs/comparacao.mp4">Baixar o vídeo em Full HD, 60 quadros por segundo</a></sub>

</div>

## Por que usar

- **Sensação de 240 Hz:** movimentos rápidos ficam mais fluidos e fáceis de acompanhar.
- **Usa o seu cursor:** o rastro acompanha o ponteiro que você já tem, inclusive os personalizados.
- **Do seu jeito:** ajuste a intensidade, a duração e a velocidade em que o efeito aparece.
- **Discreto:** fica na bandeja e pode pausar sozinho em tela cheia.
- **Simples:** um arquivo só, sem instalação.

## Como usar

1. **[Baixe o CursorMotion.zip](https://github.com/jaguarcrazy/CursorMotion/releases/latest/download/CursorMotion.zip)** e extraia para uma pasta fixa.
2. Abra o **CursorMotion.exe**.
3. Ajuste o rastro e feche a janela. O efeito continua ligado, com o ícone perto do relógio.

Para sair, clique com o botão direito no ícone e escolha **Sair**.

> [!NOTE]
> O programa não tem assinatura digital, então o Windows pode mostrar o aviso "O Windows protegeu o computador". Se preferir, [compile você mesmo](#compilar) a partir do código.

## Ajustes

<div align="center">

<img src="docs/janela.png" width="360" alt="Janela de ajustes do CursorMotion">

| Ajuste | O que faz |
| --- | --- |
| **Intensidade** | Opacidade do rastro |
| **Duração do rastro** | Tempo até o rastro sumir, de 10 a 150 ms |
| **Velocidade mínima** | Só mostra o rastro acima dela |
| **Esconder o cursor** | Em movimentos rápidos, mostra só o rastro |
| **Pausar em tela cheia** | Desliga o efeito em jogos e apresentações |
| **Iniciar com o Windows** | Abre direto na bandeja |

</div>

Os ajustes ficam em `CursorMotion.ini`, ao lado do programa.

## Perguntas frequentes

<details>
<summary><b>Ele transforma meu monitor em 240 Hz?</b></summary>

Não. A taxa de atualização do monitor continua a mesma. O desfoque preenche os saltos do cursor, e isso dá uma sensação de fluidez parecida.
</details>

<details>
<summary><b>Quais ajustes aparecem nos vídeos?</b></summary>

Intensidade 50%, duração 29 ms, velocidade mínima em zero e cursor escondido a partir de 20 cm/s. São os mesmos que já vêm no ZIP.
</details>

<details>
<summary><b>Quais versões do Windows funcionam?</b></summary>

Windows 10 (versão 1703 ou mais nova) e Windows 11, de 64 bits.
</details>

<details>
<summary><b>Por que aparecem dois processos no Gerenciador de Tarefas?</b></summary>

O segundo fica parado e só devolve o cursor se o programa for encerrado enquanto ele está escondido.
</details>

<details>
<summary><b>O rastro aparece em todo lugar?</b></summary>

Quase. Ele não aparece por cima do menu Iniciar.
</details>

<details>
<summary><b>Como removo o programa?</b></summary>

Desligue "Iniciar com o Windows", saia pelo ícone da bandeja e apague a pasta.
</details>

## Compilar

Com o [Windhawk](https://windhawk.net) instalado, que já traz o compilador:

```powershell
powershell -ExecutionPolicy Bypass -File .\compilar.ps1
```

Para usar outro `clang++` com MinGW-w64, passe o caminho em `-Compiler`. O efeito está em `src/engine.cpp`; a janela, a bandeja e os ajustes, em `src/main.cpp`.

## Créditos e licença

O motor do efeito foi portado do mod [Pointer Afterimage Motion Blur](https://github.com/sidlikesgrapess/CursorMotionBlur), de **sidlikesgrapess**. A versão independente, a interface e os vídeos foram feitos com ajuda do Claude.

Distribuído sob a [Unlicense](LICENSE) (domínio público), a mesma do projeto original.
