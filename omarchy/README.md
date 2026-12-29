# Life Saver on Omarchy

The `life-saver.idle` plugin launches `~/.local/bin/life-saver --screensaver` when the session reaches its screensaver timeout. The plugin is based on the Airport Saver idle plugin, which is a clone of Omarchy’s built-in `omarchy.idle` service.

## Installation and activation

Follow the [build and install instructions](../README.md#install-on-omarchy), then copy and activate the plugin using the [Omarchy setup steps](../README.md#activate-on-omarchy).

These are the relevant settings in `~/.config/omarchy/shell.json`. Merge them into the existing file and keep your other plugins and settings. If you already use a custom idle service, replace its entry in `plugins` so that only Life Saver handles the idle timers.

```json
{
  "plugins": [
    {"id": "life-saver.idle"}
  ],
  "disabledPlugins": [
    "omarchy.idle"
  ]
}
```

Both `idle.screensaver` and `idle.lock` are measured in seconds from the start of inactivity. The defaults are 150 seconds for the screensaver and 300 seconds for the lock. Set the screensaver timeout below the lock timeout to see Life Saver before the screen locks.

From the Omarchy session, run `omarchy plugin list` to verify that Life Saver is the only enabled idle plugin. Run `omarchy shell idle status` to see the active timeouts and whether Stay Awake or an application is suppressing inactivity handling. To test the visual effect directly, run `~/.local/bin/life-saver --screensaver` and press Esc to exit.

## Restore your previous screensaver

Edit `~/.config/omarchy/shell.json` again.

- To restore the stock Omarchy screensaver, remove the `life-saver.idle` entry from `plugins` and remove `"omarchy.idle"` from `disabledPlugins`.
- To restore Airport Saver or another idle clone, replace `life-saver.idle` in `plugins` with the previous plugin’s ID, such as `airport-saver.idle`. Keep `"omarchy.idle"` in `disabledPlugins`.

Save the file and run `omarchy plugin list` to verify that the restored idle service is enabled.
