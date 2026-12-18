# Miette

![Miette chatting beside an example conversation](docs/chat.png)

Miette is an animated desktop companion for Wayland. Double-click her to chat, rub her ears to hear a purr, or ask her to set a timer while you work. Her expressions follow the conversation. She stays in the corner above ordinary windows and only takes clicks on her silhouette and open controls.

[![Test](https://github.com/derekszen/miette/actions/workflows/test.yml/badge.svg)](https://github.com/derekszen/miette/actions/workflows/test.yml) · [MIT license](LICENSE)

## Build and run

Use a compositor supporting `wlr-layer-shell` (tested on headless Sway; designed for Omarchy / Hyprland). Build dependencies: C++17, CMake 3.21+, Qt 6.9+ with Quick, Quick Controls, Multimedia and SVG, and LayerShellQt. On Arch Linux install `base-devel cmake qt6-declarative qt6-multimedia-ffmpeg qt6-svg layer-shell-qt`.

```sh
git clone https://github.com/derekszen/miette.git
cd miette
bin/test
cmake --install build --prefix ~/.local
miette
```

You can also run `./build/miette` without installing. Installation adds **Miette** to your launcher, not to autostart. The pet works without a model.

## Connect a model

Install the [Pi CLI](https://pi.dev/) (tested with 1.10.0), configure an authenticated provider in Pi and ensure `pi` is on the app launcher's `PATH`. Miette uses your existing Pi credentials. It does **not** ship a model, account, router, or API key.

The default is **`ai-router` / `codex-max`**, a custom Pi provider and model. If you use a different provider, find its exact ID and model with `pi --list-models`, then run:

```sh
MIETTE_PROVIDER=your-provider MIETTE_MODEL=your-model miette
```

Choose an image-capable model for screen questions. Verify the default route independently with `pi --provider ai-router --model codex-max --no-session --no-tools --no-extensions --no-mcp -p 'Say hello'`. Requests may use paid inference. No connection is needed for petting unless you opt into proactive replies.

## Try it

- **Double-click Miette** or right-click → **Chat**. Enter sends; Stop cancels generation. Try “Can you explain this error?” with **Screen region**, then select a rectangle and review the thumbnail before sending. Remove or close chat to discard an unsent capture.
- **Options → Memory:** pin preferences or project details across restarts. The last 40 messages are kept; up to 32,000 characters of recent context go into each request. Clear chat and memory with a second confirmation.
- **Dictate** records up to 45 seconds. Stop the mic, edit the transcript, then send. **Options → Read replies aloud** uses an English synthetic voice. Requires FFmpeg with PulseAudio input, configured [Voxtype](https://voxtype.io/) with a transcription model, and `espeak-ng`. Screen selection uses `slurp` and `grim`.
- **Options → Let Miette start conversations** enables model replies to head pats (at most once a minute) and one check-in after a 30-minute pause. Off by default, resets at exit. Hidden replies show a badge, not their contents.
- **Ask for an action**, e.g. “Set a 15-minute timer.” Miette can propose a timer (one at a time, 1–180 minutes, while running) or launch your browser, home folder, terminal or calculator. Every proposal requires **Allow**. App launchers are `omarchy-launch-browser`, `xdg-open`, `omarchy-launch-terminal`, and `omacalc`. These actions are unavailable on image requests and proactive turns. She cannot execute model-generated commands, edit arbitrary files or operate other apps.

![Miette sitting and purring after a head rub](docs/miette.png)

| Mouse | Key when focused | Action |
| --- | --- | --- |
| Double-click or select Chat | C | Open chat |
| Options in chat | Ctrl+, | Memory and companion preferences |
| Rub or click her head | Space | Purr and float hearts |
| Click face / outfit | | Wink / hop |
| Right-click | ? | Controls |
| Mute / Unmute | M | Toggle sound |
| Switch sides | S | Move between lower corners |
| Close | Esc | Hide chat or controls |
| Quit | Q | Exit |

Single-letter shortcuts are disabled while chat is open. Miette starts unmuted on the right each time.

## Privacy and testing

Miette calls Pi in JSON mode with tools, MCP, extensions, project context and session persistence disabled. It sends the message, recent text, pinned memory, local time and any explicitly attached image to your chosen provider via Pi. The provider's own retention and billing policies apply. A screenshot is attached only once; the text of the answer can remain in history. No always-on microphone or screen monitoring. Voxtype uses your own transcription configuration, which may be local or remote.

History is **unencrypted**, saved with owner-only permissions in `$XDG_DATA_HOME/miette/conversation.json` (normally `~/.local/share/miette/`). Clearing local data does not erase provider records. Captures and recordings use a private temporary directory. Keep secrets out of messages and selected regions.

`bin/test` runs offline with test doubles. `MIETTE_LIVE_TEST=1 bin/test` additionally makes three real requests to the default route using synthetic conversation data and a solid-color test image. It does not open apps, capture your screen or use the microphone.
