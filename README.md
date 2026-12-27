# CursorMotion

**Dê movimento ao seu mouse.**

O CursorMotion adiciona um desfoque de movimento ao ponteiro do Windows. Cada gesto deixa um rastro suave, feito do seu próprio cursor, que se desfaz em milésimos de segundo. Quando o mouse para, o rastro some e a tela fica limpa.

- **Usa o seu cursor:** o rastro acompanha o ponteiro que você já tem, inclusive os personalizados.
- **Do seu jeito:** ajuste a intensidade, a duração e a velocidade em que o efeito aparece.
- **Discreto:** fica na bandeja e pode pausar sozinho em tela cheia.
- **Simples:** um arquivo só, sem instalação. Gratuito e de código aberto.

## Baixar

Pegue o `CursorMotion.zip` na página de **Releases**, extraia para uma pasta fixa e abra o `CursorMotion.exe`.

Requer Windows 10 (versão 1703 ou mais nova) ou Windows 11, 64 bits.

O programa não tem assinatura digital, então o Windows pode mostrar o aviso "O Windows protegeu o computador". Se preferir, compile você mesmo a partir do código (veja abaixo).

## Ajustes

| Ajuste | O que faz |
| --- | --- |
| Intensidade | Opacidade do rastro |
| Duração do rastro | Quanto tempo o rastro leva para sumir (10 a 150 ms) |
| Velocidade mínima | Só mostra o rastro acima dessa velocidade |
| Esconder o cursor em movimentos rápidos | Mostra só o rastro enquanto o mouse corre |
| Pausar em tela cheia | Desliga o efeito em jogos e apresentações |
| Iniciar com o Windows | Abre direto na bandeja |

Fechar a janela mantém o efeito ligado. Para sair, clique com o botão direito no ícone da bandeja e escolha **Sair**. Os ajustes ficam em `CursorMotion.ini`, ao lado do programa.

## Limitações

- O rastro não aparece por cima do menu Iniciar.
- Aparecem dois processos no Gerenciador de Tarefas. O segundo fica parado e só devolve o cursor se o programa for encerrado enquanto ele está escondido.

## Compilar

Com o [Windhawk](https://windhawk.net) instalado, que já traz o compilador:

```powershell
powershell -ExecutionPolicy Bypass -File .\compilar.ps1
```

Para usar outro `clang++` com MinGW-w64, passe o caminho em `-Compiler`.

- `src/engine.cpp`: o efeito
- `src/main.cpp`: a janela, a bandeja e os ajustes

## Créditos

O motor do efeito foi portado do mod [Pointer Afterimage Motion Blur](https://github.com/sidlikesgrapess/CursorMotionBlur), de **sidlikesgrapess**, publicado sob a Unlicense. A versão independente e a interface foram feitas com ajuda do Claude.

## Licença

[Unlicense](LICENSE) (domínio público), a mesma do projeto original.
