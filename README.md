# Miette

![Miette sitting and purring after a head rub](docs/miette.png)

Miette is a small animated catgirl for Omarchy / Hyprland. Launch **Miette** from the app launcher or run `miette`. She sits above ordinary windows in the lower-right corner. Sweep the pointer back and forth over her hair or ears, **without holding a button**, to make her close her eyes, blush and purr. Keep stroking to extend the purr.

| Mouse | Keyboard when focused | Action |
| --- | --- | --- |
| Rub or click her head | Space | Purr and float hearts |
| Click her face | | Wink |
| Click her outfit, paws or tail | | Hop |
| Right-click | ? | Show controls |
| Select Mute / Unmute | M | Toggle the purr sound |
| Select Switch sides | S | Move between lower corners |
| Select Close | Esc | Dismiss controls |
| Select Quit | Q | Exit |

Only the avatar receives pointer events, not clicks in other apps. The Wayland input region follows the resting silhouette so it stays steady as she moves. While the controls are open, the full little window accepts clicks. Sound is synthesized locally; no network, microphone, global input hook or external assets are needed.

## Build and install

Use a Wayland compositor supporting `wlr-layer-shell`. The Arch dependencies are `base-devel`, `cmake`, `qt6-declarative`, `qt6-svg`, `qt6-multimedia-ffmpeg` and `layer-shell-qt`.

```sh
bin/test                          # Build and run the offscreen Qt tests
cmake --install build --prefix ~/.local
miette                            # Or use Super + Space and search for Miette
```

To try the build without installing it, run `./build/miette`. The launcher entry doesn't enable autostart. Miette starts unmuted on the right each time.
