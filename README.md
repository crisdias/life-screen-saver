# Life Saver

Life Saver is a standalone Linux screensaver based on Conway’s Game of Life and three related cellular automata. In screensaver mode, each monitor runs its own simulation on a grid that wraps at the edges. Life Saver uses the active Omarchy theme’s colors when available and a built-in palette otherwise.

![Four Life Saver variants running side by side](docs/preview.gif)

## Install on Omarchy

Install the build dependencies, then clone, build, and install Life Saver. The plugin targets the Omarchy 4.6.3 shell.

```bash
sudo pacman -S --needed git gcc make pkgconf sdl2-compat libpng
git clone https://github.com/crisdias/life-screen-saver.git
cd life-screen-saver
make
make test
make install
```

`make install` puts the executable at `~/.local/bin/life-saver` and installs a desktop entry and icon. Keep the default install location for the Omarchy plugin. On other Linux distributions, build with a C++17 compiler, GNU Make, pkg-config, SDL2, and libpng, then run the same make commands.

## Activate on Omarchy

Run these commands from the cloned repository to validate and copy the idle plugin.

```bash
omarchy plugin validate omarchy/life-saver.idle &&
  mkdir -p ~/.config/omarchy/plugins &&
  cp -r omarchy/life-saver.idle ~/.config/omarchy/plugins/
```

Open `~/.config/omarchy/shell.json` and make both changes in the same edit.

- In `plugins`, add `{"id": "life-saver.idle"}` to use Life Saver in place of the stock screensaver. If an idle clone such as Airport Saver is already selected, replace its entry instead. For Airport Saver, replace `{"id": "airport-saver.idle"}` with `{"id": "life-saver.idle"}`.
- In `disabledPlugins`, add `"omarchy.idle"` if it is missing. Create either array if it is missing. Keep the other entries and save the file.

Omarchy reloads the configuration on save. From the Omarchy session, verify that `life-saver.idle` is enabled, that the other idle services are disabled, and that the timeouts match your settings.

```bash
omarchy plugin list
omarchy shell idle status
```

Let the session sit idle until the screensaver starts. The plugin reads the screensaver and lock delays from the `idle` settings in `shell.json`. See the [Omarchy plugin guide](omarchy/README.md) for a JSON example and instructions to restore your previous screensaver.

## Run Life Saver

```bash
~/.local/bin/life-saver
~/.local/bin/life-saver --screensaver
~/.local/bin/life-saver --rule highlife --fullscreen
~/.local/bin/life-saver --help
```

The first command opens a window. Use `--screensaver` to preview the screensaver on every monitor and `--fullscreen` to run it on one monitor. In auto mode, Life Saver starts with a random rule and runs each rule for 32 seconds at 9 generations per second, with a brief reveal before each simulation. Adjust the defaults with `--seconds`, `--rate`, and `--cell`. Selecting a specific rule stops the rotation.

| Key | Rule | Appearance and behavior |
|---|---|---|
| 1 | `conway` | Rounded squares change color as they age. B3/S23. |
| 2 | `immigration` | Circles inherit the majority color of their three parents. B3/S23. |
| 3 | `highlife` | Hexagons with replicating patterns. B36/S23. |
| 4 | `brain` | Diamonds fire with two active neighbors and spend one generation in a refractory state after firing. |
| 0 | `auto` | Resume rule rotation. |

## Opening scenes

![The nine Life Saver opening scenes](docs/openings.gif)

Each opening draws an initial population from live cells. The selected rule takes over once the opening is visible. By default each monitor shuffles all nine scenes, showing each once per round. War starts with Immigration in automatic playback.

| Scene | Starting population |
|---|---|
| `big-bang` | A concentrated burst at the center |
| `war` | Two opposing colonies in inherited colors under Immigration |
| `panspermia` | A seeded planet, a moon and inbound trails |
| `invasion` | A mothership and two waves of ships above a colony |
| `omarchy` | The Omarchy wordmark built from live cells |
| `galaxy` | A spiral galaxy |
| `kaleidoscope` | A mirrored pattern |
| `eclipse` | A crescent and a broken halo around a dark center |
| `circuit` | A network of circuit traces |

```bash
life-saver --list-scenes
life-saver --seconds 5
life-saver --scene omarchy --rule conway
life-saver --scene war --rule immigration --fullscreen
life-saver --scene galaxy --rule brain --seed 37
```

Use `--scene` to keep one opening while the rules rotate. Specify both a scene and a rule to keep that combination. In window mode, press Left or Right to browse and pin a scene, 1–4 to change the rule, or 0 to resume automatic selection of both.

Click to drop a glider in Conway, a replicator in HighLife, or a small cluster in Brian’s Brain. In Immigration, left and right clicks plant rival colonies. Press the period key to pause and advance one generation at a time.

Press R to reseed and Space to pause. Esc, Enter, and Q quit in any mode. In `--screensaver` mode, only the quit keys are active.

Life Saver reseeds an empty grid. When 18 consecutive generations match states already seen in its 64-generation history, it adds a pattern to a sparsely populated area. Cell trails last six generations. In Brian’s Brain, the first trail frame represents the refractory state.

The Omarchy scene uses a cellular rendering of the Omarchy logo. See the [Omarchy license notice](omarchy/life-saver.idle/LICENSE).

## Save a generation as an image

```bash
~/.local/bin/life-saver --rule immigration --seed 21 --cell 7 --size 840x448 --frames 55 --snapshot /tmp/life-saver.png
```

Omit `--frames` to capture the opening itself. Use the same seed, scene, dimensions, cell size, rule, and generation to reproduce the composition. Colors depend on the theme loaded at startup. Snapshot mode uses a software renderer and runs without a window.
