# Life Saver no Omarchy

O plugin `life-saver.idle` usa `~/.local/bin/life-saver --screensaver` como protetor de tela de inatividade. A integração deriva do plugin do Airport Saver, baseado no serviço `omarchy.idle`. Os tempos vêm de `idle.screensaver` e `idle.lock` em `~/.config/omarchy/shell.json`.

## Instalar

Com o executável do Life Saver instalado em `~/.local/bin/life-saver`, rode estes comandos na raiz do projeto:

```bash
omarchy plugin validate omarchy/life-saver.idle
mkdir -p ~/.config/omarchy/plugins
cp -r omarchy/life-saver.idle ~/.config/omarchy/plugins/
```

O Omarchy descobre o plugin pela pasta instalada. A seleção do protetor é feita em `shell.json`.

## Escolher o protetor de tela

No Omarchy 4.6.3, abra `~/.config/omarchy/shell.json`. Para trocar do Airport Saver para o Life Saver, substitua `"id": "airport-saver.idle"` por `"id": "life-saver.idle"` na lista `plugins`, mantendo `"omarchy.idle"` na lista `disabledPlugins`. Salve o arquivo. O shell aplica a mudança ao detectar o salvamento.

Se você estiver usando o protetor padrão, acrescente `{"id": "life-saver.idle"}` a `plugins` e `"omarchy.idle"` a `disabledPlugins` na mesma edição. Mantenha um único serviço de inatividade selecionado.

Para voltar ao Airport Saver, troque o ID de volta para `airport-saver.idle`. Para voltar ao padrão, remova a entrada do serviço personalizado de `plugins` e remova `"omarchy.idle"` de `disabledPlugins`.

Confira a seleção e os tempos pelo terminal:

```bash
omarchy plugin list | awk 'NR == 1 || $1 ~ /^(airport-saver|life-saver|omarchy)\.idle$/'
omarchy shell idle status
```

Para testar a tela cheia manualmente, rode `~/.local/bin/life-saver --screensaver`. O teste manual abre o aplicativo diretamente.
