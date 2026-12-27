# GD AI Bridge

[![Geometry Dash 2.2091](https://img.shields.io/badge/Geometry%20Dash-2.2091-brightgreen?style=for-the-badge)](https://github.com/RibomX/GD-AI-bridge/releases/latest)
[![Geode v6](https://img.shields.io/badge/Geode-v6-blue?style=for-the-badge)](https://geode-sdk.org)
[![Latest release](https://img.shields.io/github/v/release/RibomX/GD-AI-bridge?style=for-the-badge&label=latest)](https://github.com/RibomX/GD-AI-bridge/releases/latest)

> [!IMPORTANT]
> ## v0.4.0: AI chat in the editor – now on your Android phone too
> - **Chat in the editor on your phone** – tap the **AI** button, write what you want, and watch it being built live on the phone.
> - **The AI tests its own levels** – it plays the level right in your game, sees where it died and fixes it.
>
> **What must be running:**
> 1. **The AI on your computer** (Claude, ...). It does the work, the phone alone isn't enough. Both must be on the same Wi-Fi.
> 2. **A level open in the editor on the phone.** Keep the game on the screen – when the phone locks or you open another app, the AI has to wait.
>
> iPhone isn't supported.
>
> **Phone users, until about December 30:** you have to [change one line](#phone-users-one-extra-step-until-december-30) in your AI's config, because the AI adapter **isn't in the mod file** and the new one isn't on npm yet. Your AI can do it for you – just send it the ready-made message. PC users don't change anything.
>
> **[Download v0.4.0](https://github.com/RibomX/GD-AI-bridge/releases/tag/v0.4.0)** · [Install on Android](#install-on-android) · [How to update](#updating-from-an-older-version)

A Geode mod that lets **any AI** read and edit levels in the Geometry Dash editor.
Ask Claude, ChatGPT or any other AI to build, inspect or change your level, and watch it happen live in the editor.

Supports Geometry Dash 2.2091 on Windows and Android, Geode 6.0.0+.

## What's new in v0.4.0

- **Android** – the same mod file now works on Windows and Android. Pair the phone with your PC once with a code. See [Install on Android](#install-on-android).
- **AI chat in the editor on the phone** – the same chat as on PC, with *Undo AI changes*. The AI app runs on your PC, and a level must be open in the editor on the phone.
- **AI playtests on the phone** – the AI plays the level in the game on your phone to check that it can be beaten
- **Easier listening** – just write *"GD"* to your AI and it starts listening to the in-game chat. It also goes on listening after a task you gave it in the AI app.
- **Saves your usage** – after 15 quiet minutes the AI stops listening. Write *"GD"* again to go on.

*Easier listening* and *Saves your usage* are part of the AI adapter 0.4.0, which comes to npm around December 30.

## What's new in v0.3.0

- **AI chat in the editor** – an *AI* button next to the delete button opens a chat styled like level comments. Write what you want to build or change; the AI connected through MCP picks it up, edits the level live and answers in the chat. The chat is saved per level.
- **Undo AI changes** – one click undoes everything the AI changed for your last message
- **The AI can see the level** – `gd_screenshot` gives it a picture of the editor view (also of other parts of the level), so it can check and fix how things look
- **Level settings** – song, start mode and speed, mini/dual/flipped gravity, platformer, background, ground and colors (`gd_get_level_settings`, `gd_set_level_settings`)
- **Coloring tips** for the AI in `gd_reference`: color channels, fully colorable objects and color triggers

Update both parts: the mod file (v0.3.0) and the AI adapter (0.3.0 – `npx` downloads it automatically, just restart your AI app).

## What's new in v0.2.5

- **Works on the new Geometry Dash 2.2091** with Geode v6 – live editing, AI playtests and working while minimized are back
- Same features as v0.2.0, re-tested in the game: building, ASCII map, undo, playtests (identical results) and jump physics (unchanged in 2.2091)

### What to do, depending on your Geometry Dash version

| | Geometry Dash 2.2091 (most players) | Geometry Dash 2.2081 (not updated) |
| --- | --- | --- |
| **New here** | Install Geode v6, then do [step 1](#1-install-the-mod) and [step 2](#2-connect-your-ai). | Use [mod v0.2.0](https://github.com/RibomX/GD-AI-bridge/releases/tag/v0.2.0) with Geode 5, and do step 2. |
| **Already using GD AI Bridge** | Update Geode to v6, then replace the mod file with the latest version (see [Updating](#updating-from-an-older-version)). Your AI config stays the same. | Nothing to change. |

On 2.209 (before the 2.2091 patch) there is no Geode support, so the mod doesn't run there. Offline mode and `.gdlvl` level files still work without the mod.

## What's new in the AI adapter 0.2.1

Only the AI connection was updated, and you get it automatically (`npx` always downloads the newest adapter; just restart your AI app).

- **Level files** – the AI can save the level it built as a `.gdlvl` file on your Desktop, and you import it in Geometry Dash 2.209+ with the *Import* button – even while the game is running
- **Works without the mod** – offline mode (the AI builds while the game is closed) is tested on 2.209 saves

## What's new in v0.2.0

- **Build much faster** – new tools fill areas, draw lines of objects, copy/repeat sections, move and edit objects in one step instead of placing every block separately
- **AI tests its own levels** – plays the level with planned inputs (up to 4x speed) and reports where and on what the player died
- **Measured physics** – jump heights and lengths per speed, pads, orbs and ship, so the AI builds beatable jumps on the first try
- **ASCII map + compact object list** – the AI sees the level layout for a fraction of the tokens
- **Works while minimized** – in the editor the game keeps running in the background
- **Offline mode** – with the game closed, the AI can list, create and edit your local levels directly in the save file (with automatic backups)

Coming from v0.1.0? See [Updating](#updating-from-an-older-version).

## What the AI can do

- **Build fast** – place single objects, or fill areas, draw lines, copy and repeat whole sections in one step
- **See the level** – a cheap ASCII map of any area, plus a compact object list
- **Test its own work** – play the level with planned inputs and get back where and on what the player died
- **Know the physics** – jump heights and lengths per speed, pads, orbs and ship, measured in-game
- **Work on your phone** – build live in Geometry Dash on Android, over your home Wi-Fi
- **Work in the background** – on PC the game keeps running while minimized in the editor
- **Work with the game closed** – list, create and edit your local levels directly in the save file
- **Make level files** – save a level as a `.gdlvl` file to import in Geometry Dash 2.209+
- **Chat with you in the editor** – you write in the in-game AI chat, the AI answers there
- **Look at the level** – screenshots of any part of the level, without the editor buttons
- **Change level settings** – song, start mode and speed, background, ground and colors

Everything the AI does is a normal editor action, so Ctrl+Z works as usual.

> AI testing is for checking your level while you build. Verifying a level for upload is up to you – the mod never verifies levels.

## Installation

### 1. Install the mod

On a phone? Follow [Install on Android](#install-on-android) instead, then do step 2 on your PC.

1. Install [Geode](https://geode-sdk.org) if you don't have it yet.
2. Download `ribomdev.gd-ai-bridge.geode` from the [latest release](https://github.com/RibomX/GD-AI-bridge/releases/latest).
3. Put it into your `Geometry Dash/geode/mods` folder (in game: Geode menu → settings icon → *Open Mods Folder*).
4. Restart Geometry Dash.

#### Updating from an older version

1. Close Geometry Dash. If you are on Geometry Dash 2.2091, make sure Geode is v6 (run the [Geode installer](https://geode-sdk.org) again if it isn't).
2. In the mods folder, delete the old `ribomdev.gd-ai-bridge.geode` (and any `ribomdev.gd-ai-bridge (1).geode`). Keep only the new file – if there are two, Geode may load the old one.
3. Start the game. In the mod list you should see the new version.

Your AI connection doesn't need any changes: `npx` downloads the newest adapter automatically.

> This mod isn't in Geode's mod index, which doesn't accept mods whose code was mostly written with AI. It is only available here on GitHub.

### 2. Connect your AI

Install [Node.js](https://nodejs.org) (the LTS version), then pick your AI below.

#### AI in the terminal – one command

Run the command for your AI once in a terminal, then restart the AI.

**Claude Code**

```bash
claude mcp add -s user geometry-dash -- cmd /c npx -y gd-ai-bridge-mcp
```

**Gemini CLI**

```bash
gemini mcp add -s user geometry-dash cmd /c npx -y gd-ai-bridge-mcp
```

**Codex CLI**

```bash
codex mcp add geometry-dash -- cmd /c npx -y gd-ai-bridge-mcp
```

#### AI apps – paste into the config file

1. Open the app's MCP config file:

   | App | Where |
   | --- | --- |
   | Claude Desktop | *Settings → Developer → Edit Config* |
   | Cursor | *Settings → MCP → Add new MCP server* |
   | LM Studio | *Program* tab → *Install* → *Edit mcp.json* |

2. Look at what's inside and pick the matching case.

   **The file is empty, or only contains `{}`** – replace everything with:

   ```json
   {
     "mcpServers": {
       "geometry-dash": {
         "command": "cmd",
         "args": ["/c", "npx", "-y", "gd-ai-bridge-mcp"]
       }
     }
   }
   ```

   **The file already has `"mcpServers"` with other servers** – don't paste a second `{ ... }` block.
   Add only the `"geometry-dash"` entry inside the existing `"mcpServers"`, and put a comma between it and the next server:

   ```json
   {
     "mcpServers": {
       "geometry-dash": {
         "command": "cmd",
         "args": ["/c", "npx", "-y", "gd-ai-bridge-mcp"]
       },
       "some-other-server": {
         "command": "...",
         "args": ["..."]
       }
     },
     "preferences": { "...": "..." }
   }
   ```

   Everything outside `"mcpServers"` (like `"preferences"` above) stays exactly as it was.

   You can also add it *after* the other servers. Either way, the rule is: **every server's closing `}` needs a comma, except the last one.**

   **The file has other settings but no `"mcpServers"`** – add `"mcpServers"` as the first entry, with a comma after it:

   ```json
   {
     "mcpServers": {
       "geometry-dash": {
         "command": "cmd",
         "args": ["/c", "npx", "-y", "gd-ai-bridge-mcp"]
       }
     },
     "preferences": { "...": "..." }
   }
   ```

3. Save the file and fully restart the app (Claude Desktop: right-click its tray icon → *Quit*, then open it again).

> **VS Code** uses `.vscode/mcp.json` and the key is `"servers"` instead of `"mcpServers"`; the `"geometry-dash"` entry is the same.

> **Careful:** a single missing comma or extra `}` stops the app from loading *any* MCP server. If nothing shows up after the restart, check the commas and braces first.

### 3. Use it

**Live (game open):** open a level in the editor and ask your AI something like *"build me a short neon level with a ship part, and test that it's beatable"*.
You can minimize the game while the AI works – in the editor it keeps running (mod setting *Keep running when minimized*).

**In-game chat:** write *"GD"* to your AI (or *"listen to the GD chat"*). Then click the **AI** button in the editor (next to the delete button) and write there – the AI reads your messages, builds, and answers in the chat. The panel shows whether the AI is connected or working.
The AI listens only while its conversation runs: if the panel says *AI not connected*, ask it to listen again. **Undo AI changes** undoes everything the AI did for your last message (level settings like colors and song aren't part of the editor's undo, so they stay).

**Offline (game closed):** close Geometry Dash completely and ask your AI to *"create a new level called Neon Run and build ..."*. It edits your save file directly; you'll see the level next time you start the game.
Before its first change, the AI backs up your save file as `CCLocalLevels.dat.gdaibridge-backup-<date>` next to it (`%LOCALAPPDATA%\GeometryDash`; the last 5 are kept).
Playtests need the game, so offline the AI can build but not test.

> Don't start the game while the AI is editing offline. The AI stops writing as soon as it sees the game running, but the game would overwrite changes made after it started.

## Install on Android

You need the full Geometry Dash from Google Play (not Lite), version 2.2091, and a **PC on the same Wi-Fi** where your AI app runs.

**On the PC:** do [step 2](#2-connect-your-ai), and until about December 30 also the [extra step](#phone-users-one-extra-step-until-december-30) below. The mod itself doesn't have to be installed there.

**On the phone:**

1. Install [Geode for Android](https://geode-sdk.org/install) and start the game through it. Geode keeps its own save, so your levels aren't there at first – to bring them over, save in your account in the normal game and load in Geode.
2. Download `ribomdev.gd-ai-bridge.geode` from the [latest release](https://github.com/RibomX/GD-AI-bridge/releases/latest). If your browser adds `.zip` to the name, rename it back.
3. In the game, open the Geode mod list, choose to install a mod from a file and pick the downloaded file. (The first time only a warning appears – press the button again.) Restart the game.

**Connect them (once):**

1. On the phone, open a level in the editor, tap **AI**, then **Connect PC**. If Android asks about *nearby devices* or the *local network*, allow it.
2. The panel shows an address and a code. Write them to your AI on the PC, for example:
   > Connect to GD on my phone. Address 192.168.1.23, code 482 913
3. When the panel says *AI connected*, write from the phone.

Next time *"connect to my phone"* is enough. To work on the PC again, say *"connect to GD on this PC"*.

### Phone users: one extra step until December 30

> [!WARNING]
> **The mod file doesn't contain the AI adapter.** GD AI Bridge has two parts:
>
> | Part | Where it runs | How you get it |
> | --- | --- | --- |
> | **Mod** (`.geode`) | in the game, on your phone | you download it |
> | **AI adapter** | on your PC, next to your AI | your AI downloads it, from the place written in its config |
>
> The new adapter (0.4.0) isn't on npm until about **December 30**. Until then, one line in your AI's config on the PC has to point to GitHub instead.

**Easiest: let your AI do it.** If your AI can edit files on your PC (Claude Code, Cursor, Codex, Gemini CLI, ...), copy this and send it:

```text
Set up GD AI Bridge for my phone: https://github.com/RibomX/GD-AI-bridge
In my MCP config (the one of the AI app I use), set the "geometry-dash" server to
command: cmd
args: /c, npx, -y, https://github.com/RibomX/GD-AI-bridge/releases/download/v0.4.0/gd-ai-bridge-mcp-0.4.0.tgz
Add the server if it isn't there. Make a backup of the file first and don't change anything else in it.
Then tell me to restart the app.
```

**Your AI can't edit files (a normal chat)? Copy the file to it and back:**

1. Open the config file ([step 2](#2-connect-your-ai) says where it is) and save a copy of it somewhere, just in case.
2. Copy everything in it, paste it into the chat and add this message:

   ```text
   This is my MCP config file. Set the "geometry-dash" server to
   "command": "cmd", "args": ["/c", "npx", "-y", "https://github.com/RibomX/GD-AI-bridge/releases/download/v0.4.0/gd-ai-bridge-mcp-0.4.0.tgz"]
   Add the server if it isn't there. Don't change anything else.
   Send me back the whole file, so I can paste it in.
   ```

3. Replace everything in the config file with what the AI sent, save, and fully restart the app.

> **Look for passwords first.** Other servers in the file may contain API keys or tokens (often under `"env"`). Replace them with `XXX` before you paste the file into a chat, and put them back afterwards.

**Or change just the line yourself:**

**AI apps (Claude Desktop, Cursor, ...)** – in the config file from [step 2](#2-connect-your-ai), replace the `"args"` line of `"geometry-dash"` with this one, save, and fully restart the app:

```json
"args": ["/c", "npx", "-y", "https://github.com/RibomX/GD-AI-bridge/releases/download/v0.4.0/gd-ai-bridge-mcp-0.4.0.tgz"]
```

**Claude Code** – run these two commands, then restart it:

```bash
claude mcp remove -s user geometry-dash
claude mcp add -s user geometry-dash -- cmd /c npx -y https://github.com/RibomX/GD-AI-bridge/releases/download/v0.4.0/gd-ai-bridge-mcp-0.4.0.tgz
```

**After December 30, change it back** to `"args": ["/c", "npx", "-y", "gd-ai-bridge-mcp"]`. Otherwise your AI stays on 0.4.0 and gets no more updates. This page will say when npm is ready.

Only building on PC? Don't change anything, everything works as before.

### Good to know

- **The AI app on the PC must stay open**, and so must its conversation. Otherwise the panel says *AI not connected*.
- **Keep a level open in the editor, with the game on the screen.** The AI can't work from the menu, and Android stops the game when the phone locks or you open another app; the AI waits and goes on when you come back. Set a longer screen timeout for bigger jobs.
- **Save your level often.** If the game is closed, unsaved changes are lost.
- Use it on your home Wi-Fi only, the connection isn't encrypted. Tap **Connect PC** again to turn it off and forget all paired PCs.
- Offline mode works on the PC only.

## Troubleshooting

| Problem | Fix |
| --- | --- |
| "Geometry Dash is running but the mod doesn't answer" | The mod isn't installed / enabled, or an old copy is loaded (see [Updating](#updating-from-an-older-version)). |
| "Game did not respond in time" | The game is loading or a popup is open; try again. If you turned off *Keep running when minimized*, restore the window. |
| "Not in the level editor" | Open a level in the editor, or close the game completely to work offline. |
| A level made offline doesn't show up | Start the game only after the AI is done. Your previous save file is in the backups next to it. |
| The PC can't connect to the phone | Both must be on the same Wi-Fi and the game open on the phone's screen. In the phone settings, open *Apps → Geode → Permissions* and allow *Nearby devices*. A VPN or ad blocker on the phone can block it too. |
| The AI says it can't connect to phones | It still runs an old adapter. Until about December 30 do the [extra step](#phone-users-one-extra-step-until-december-30); later just restart the AI app. |
| Port 7312 is taken | Change the port in the mod settings, restart the game, and set `GD_BRIDGE_URL` (e.g. `http://127.0.0.1:7400`) in the MCP config's `env`. |

---

## For developers

### API

The mod runs a small JSON API on `127.0.0.1:7312`, so anything that can make HTTP requests can use it, not just MCP clients:
function-calling models (OpenAI, Gemini, Ollama, ...) or your own scripts.

`GET /` returns the endpoint list, the coordinate system, common object IDs and measured physics, so an AI can discover everything it needs with one request.

| Method | Path | Body / query |
| --- | --- | --- |
| GET | `/status` | – |
| GET | `/objects` | `x_min`, `x_max`, `offset`, `limit`, `raw=1`, `format=compact` |
| GET | `/map` | `x_min`, `x_max`, `y_min`, `y_max` – ASCII map, one character per block |
| GET | `/selection` | `raw=1` |
| GET | `/level-string` | – |
| POST | `/objects` | `{"objects": [{"id": 1, "x": 15, "y": 15}]}` or `{"raw": "1,1,2,15,3,15;"}` |
| POST | `/objects/fill` | `{"id": 1, "x1": 15, "y1": 15, "x2": 285, "y2": 75, "step"?: 30}` |
| POST | `/objects/line` | `{"id": 8, "x1": 300, "y1": 15, "x2": 600, "step"?: 30 \| "count"?: 5}` |
| POST | `/objects/copy` | `{"uids": [...] \| "region": {...}, "dx": 300, "dy"?: 0, "times"?: 3}` |
| POST | `/objects/move` | `{"uids": [...] \| "region": {...}, "dx": 30, "dy": 0}` |
| POST | `/objects/update` | `{"uids": [...] \| "region": {...}, "set": {"rotation": 90, "props": {"21": 3}}}` |
| POST | `/objects/delete` | `{"uids": [12, 13]}` or `{"region": {"x_min": 0, "x_max": 300}}` |
| POST | `/select` | `{"uids": [12]}` |
| POST | `/undo` | – |
| POST | `/playtest` | `{"action": "start"}` / `{"action": "stop"}` |
| POST | `/test` | `{"inputs": [{"x": 255}, {"x": 900, "release": 1100}], "until_x"?, "speed"?: 1-4, "path_step"?}` |
| GET | `/screenshot` | `x`, `y` (center the picture elsewhere), `ui=1` (keep the editor UI) – returns `png_base64` and the visible area |
| GET | `/level-settings` | – |
| POST | `/level-settings` | `{"start_mode": "ship", "start_speed": "fast", "background": 5, "colors": {"background": "#287dff", "1": "#ff2d95"}}` |
| GET | `/chat/wait` | `timeout` (s, default 50, max 300) – waits for the user's next message in the in-game chat |
| POST | `/pair` | `{"code": "482913"}` – pairs a PC over Wi-Fi, returns `{"token"}` |
| POST | `/chat/reply` | `{"text": "Done!", "final"?: true}` – `final: false` only updates the "AI is working" status |

Object fields: `id`, `x`, `y`, `rotation`, `scale`, `scale_x`, `scale_y`, `flip_x`, `flip_y`, `groups`, and `props` for any other raw GD property (e.g. `{"21": 3}` sets the main color channel).
A `region` is `{"x_min", "x_max", "y_min", "y_max"}` (all optional). Fill, line and copy create at most 10 000 objects per request.
Units: 1 block = 30; grid cell centers are 15, 45, 75, ...; y = 15 is the first row above the ground.

Every change is one normal undo step, so Ctrl+Z works as usual – except `update`, which replaces the objects (they get new uids) and takes two undo steps.
Objects brought back by undo get new uids, so fetch them again before referring to them.

`/test` plays the level with the given inputs (a press without `release` is a tap) and answers when the run ends:
`result` (`passed` / `died` / `stopped` / `timeout`), position, `progress_percent`, `objects_near_death` and the player `path`.

Offline mode lives in the MCP adapter ([`mcp/offline.js`](mcp/offline.js)), not in the mod: with the game closed it serves the same routes from the save file, plus `GET /levels`, `POST /levels/open`, `POST /levels/create` and `POST /levels/export` (writes a `.gdlvl` file: the level's plist dict, gzipped and url-safe base64, as exported by GD 2.209).

Example:

```bash
curl -X POST http://127.0.0.1:7312/objects -d "{\"objects\":[{\"id\":1,\"x\":15,\"y\":15},{\"id\":8,\"x\":45,\"y\":15}]}"
```

### Security

By default the server listens on `127.0.0.1` only. Requests that carry an `Origin` header (web pages) or a foreign `Host` header (DNS rebinding) are rejected, so websites open in your browser cannot touch your levels.

With *Allow Wi-Fi connection* on, the server also accepts requests from the local network, but only with `Authorization: Bearer <token>`. A PC gets its token from `POST /pair` with the 6-digit code shown in the AI panel. A code works for 5 minutes and for one PC; after 5 wrong tries pairing is locked for a minute. The traffic is plain HTTP, so use it on a trusted network only. The adapter keeps the token in `~/.gd-ai-bridge.json`.

### Working on the MCP adapter

The adapter lives in [`mcp/`](mcp) and is published to npm as `gd-ai-bridge-mcp`. To run it from source:

```bash
cd mcp
npm install
```

Claude Code picks up the local copy automatically from [`.mcp.json`](.mcp.json) when you open this folder.

### Building the mod

Requirements: LLVM/Clang 19+ (Geode 6 is built with Clang on Windows), Visual Studio 2022 Build Tools (for the Windows SDK), CMake, Ninja, Geode CLI 4 + SDK 6.

```bash
build.bat
```

This builds `build/ribomdev.gd-ai-bridge.geode` and installs it into your Geode mods folder.

For Android you also need the Android NDK r29+. This packs both Android versions and the last Windows build into `build-dist/ribomdev.gd-ai-bridge.geode`:

```bash
ANDROID_NDK_ROOT=path/to/ndk sh build-android.sh
```

### Releasing

1. Bump `version` in `mod.json` and `mcp/package.json`, run `build.bat`, then `build-android.sh`.
2. `cd mcp && npm publish`
3. Create a GitHub release and attach `build-dist/ribomdev.gd-ai-bridge.geode`.

## License

[MIT](LICENSE)
