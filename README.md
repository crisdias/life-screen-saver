# Life Saver

Descanso de tela independente para Linux. Cada monitor recebe uma simulação própria, com bordas conectadas e cores do tema atual do Omarchy. Na ausência do tema, o aplicativo usa uma paleta interna. A prévia abaixo reúne quatro simulações. O aplicativo exibe uma por monitor, sem legendas.

![Quatro variantes em execução](docs/preview.gif)

## Usar

```bash
life-saver
life-saver --screensaver
life-saver --rule highlife --fullscreen
life-saver --help
```

O modo automático começa em uma variante aleatória e troca a cada 32 segundos a 9 gerações por segundo. Ajuste com `--seconds`, `--rate` e `--cell`. Uma regra explícita desativa a rotação.

| Tecla | Regra | Aparência e dinâmica |
|---|---|---|
| 1 | `conway` | Quadrados arredondados mudam de cor com a idade. B3/S23. |
| 2 | `immigration` | Círculos herdam a cor majoritária dos três pais. B3/S23. |
| 3 | `highlife` | Hexágonos com replicadores. B36/S23. |
| 4 | `brain` | Losangos com uma geração refratária após a ativação. Uma célula em repouso dispara com dois vizinhos ativos. |
| 0 | `auto` | Retoma a rotação. |

Na janela, use R para recomeçar e espaço para pausar. Esc, Enter e Q encerram o programa em todos os modos. Em `--screensaver`, só os atalhos de saída funcionam. O plugin do Omarchy cuida da inatividade e do bloqueio.

Quando a população zera, o programa semeia outro tabuleiro imediatamente. Quando reconhece 18 estados consecutivos que já apareceram nas últimas 64 gerações, injeta um padrão em uma região pouco ocupada. Os rastros duram seis gerações. A primeira delas representa o estado refratário em Brian’s Brain.

## Compilar e instalar

Requer C++17, GNU Make, pkg-config, SDL2 e libpng. No Omarchy instalado a API SDL2 é fornecida por sdl2-compat. A renderização usa SDL com preferência por OpenGL ES e alternativa por software. A configuração do Omarchy fica separada do executável.

```bash
make
make test
make install
```

O destino padrão é `~/.local`. [Instalação e seleção do plugin de inatividade](omarchy/README.md).

## Reproduzir uma geração sem abrir janela

```bash
life-saver --rule immigration --seed 21 --cell 7 --size 840x448 --frames 55 --snapshot /tmp/life-saver.png
```

Use a mesma semente, dimensões, tamanho de célula, variante e geração para reproduzir uma composição. As cores dependem do tema carregado ao iniciar. O modo de captura usa o renderizador por software.
