<p align="center">
  <img src="assets/banner.svg" alt="CoD 1.5x: client upgrade for Call of Duty 1.5 multiplayer" width="100%">
</p>

<p align="center">
  <b>A client-side upgrade for Call of Duty (2003) multiplayer 1.5</b><br>
  Native widescreen resolutions, Hor+ FOV, raw mouse input, working brightness in borderless,<br>
  safer and HTTPS server downloads, updates from the main menu.<br>
  United Offensive gets the same, multiplayer and singleplayer.<br>
  No patched game executable: drop in one DLL.
</p>

<p align="center">
  <img alt="Game" src="https://img.shields.io/badge/Call%20of%20Duty-1.5%20MP-4b5320">
  <img alt="Platform" src="https://img.shields.io/badge/platform-Windows%20x86-0078d4">
  <img alt="License" src="https://img.shields.io/badge/license-GPLv3-blue">
  <a href="https://github.com/JotaJazz/CoD-1.5x/actions/workflows/build.yml"><img alt="Build" src="https://github.com/JotaJazz/CoD-1.5x/actions/workflows/build.yml/badge.svg"></a>
</p>

> **Fork of [xtnded/codextended-client-1.5](https://github.com/xtnded/codextended-client-1.5)** (CoDExtended client 1.5x).
> All the original features are kept; this fork fixes bugs and adds the improvements below.

---

## ✨ What's new in this fork

### 🖥️ Display
| | |
|---|---|
| **CoD 1.5x menu** | **Options → CoD 1.5x** (or `/cod15x` in the console) has the settings of this client in one page: resolution, borderless, refresh rate, brightness, widescreen, raw mouse and more. In United Offensive multiplayer too. |
| **Native resolution** | The stock game has no 16:9 modes at all. Your desktop resolution (e.g. 1920x1080) is now available as `r_mode 10`, appears in the in-game **Video** menu with its real size, and is selected automatically on a new install (or if you were still on the stock 640×480 / 800×600). Pick any other mode and it sticks. `r_mode 11` is native too. |
| **Hor+ widescreen FOV** | On 16:9 the stock game crops the top and bottom of the view. Now `cg_fov` is the 4:3 horizontal FOV, so widescreen keeps the full vertical view and gains on the sides (`cg_fov 80` → 96.4° at 16:9). Mouse sensitivity and sniper zoom feel unchanged. |
| **Widescreen HUD** | The stock HUD is stretched to the screen width on 16:9 (round icons become ovals, text gets too big). Now it keeps its 4:3 proportions in the center of the screen, chat and game messages included; full-screen overlays still cover the whole screen and the sniper scope gets black bars. The compass and stance go to the bottom-left corner of the screen, weapon, ammo, health and the lagometer to the right edge. `cg_widescreenhud 2` keeps them in the 4:3 area, `0` for the stock behaviour. |
| **Widescreen menus** | The menus get the same fix: buttons, text and cursor keep 4:3 proportions, backgrounds still fill the screen. `ui_widescreen 0` for the stock behaviour. And a little "CoD still rocks!" in the bottom-left corner. |
| **Correct refresh rate** | In fullscreen the game could fall back to 60 Hz on a 75/144 Hz monitor. Native modes now use your desktop refresh rate, or the one you pick in the CoD 1.5x menu. |
| **Fixed borderless mode** | `r_borderless 1` rendered at an unrelated size inside a fullscreen window; it now renders at native resolution. Also fixed a memory corruption bug in the command. |
| **Brightness in borderless** | `r_gamma` is kept: in borderless something in Windows resets it a second after the game sets it, so the brightness slider did nothing. The desktop gets its own brightness back on alt-tab, on exit and after a crash. `r_ignorehwgamma 1` turns it off. |
| **High-DPI aware** | Correct native resolution and a sharp window with Windows scaling at 125% / 150%. |

### 🖱️ Input
| | |
|---|---|
| **Raw mouse input** | On by default: the mouse is read directly (WM_INPUT), ignoring Windows pointer speed and "Enhance pointer precision". 1:1 aim at any polling rate. `m_rawinput 0` for the old behaviour. |

### 💬 Quality of life
| | |
|---|---|
| **Update from the game** | At startup the client asks GitHub for the latest release; when there is a newer one, the main menu offers it in a popup (and an Auto-Update button). **Yes** downloads it, checks the DLL against the SHA-256 in the release notes and restarts the game into it. `/update` in the console does the same; during a match it installs without restarting. `cl_updatecheck 0` disables the check. |
| **HTTPS server downloads** | Servers with `sv_wwwDownload` can use `https://` addresses, and `http://` ones that redirect to it; the game's own HTTP library only knows plain HTTP. Files are checked (pk3, size) before they are used, and if the web download fails the game goes on with the normal one. `ftp://` and addresses with a user and password use the normal download. |
| **Backup master server** | The server list also asks a second master (`cl_masterServer2`, default `master.cod.pm`), so it keeps working if Activision's master goes down. Duplicates are merged. Set it to `""` to only use Activision's. |
| **Chat time** | Chat messages show the time they arrived, `[21:05] Player: gg`, on screen and in the console. `cg_chattime 0` to hide it. |
| **Console history is kept** | Up/down arrow history survives restarts (`Main\console_history.txt`, saved on quit). Lines with `rcon` or `password` are never saved. |
| **Console Tab** | Lists cvars with their value (and default when it differs; passwords are never shown). When nothing starts with the text, what contains it is listed: `fov` + Tab shows `cg_fov`. |
| **Favorites fix** | With 128 favorites, the maximum, the game lost all of them on the next start. |

### 🛡️ Safety & stability
| | |
|---|---|
| **Blocks unofficial game DLLs** | The engine extracts `cgame`/`ui`/`game` DLLs from the highest-priority pk3, which can be one a server made you download, and loading a DLL runs its code. Only the official 1.5 DLLs are loaded now (SHA-256 checked *before* loading), including the later game DLL that the Steam version installs. `cl_allowCustomDlls 1` to allow others. |
| **Safe server downloads** | The game saves each download under the name the server sends, without checking for `..`, so a server could write files outside `Main`. Only `folder/name.pk3` names are accepted now; anything else disconnects with an error. |
| **Rejects oversized download blocks** | A server sends each download block with its own length; the stock client copied that many bytes into a fixed buffer without checking, so a malicious server could overflow it. A block bigger than one network message now drops the connection instead. |
| **Version-checked patches** | Patches are applied only to the official CoDMP 1.5 (and United Offensive 1.51/1.41) exes and cgame/ui builds, never to an unknown build that would crash. |
| **Your settings stick** | Recommended settings are applied once, not forced on every start. |
| **Crash reports** | If the game crashes, a report and a small memory dump are saved in `crashes\` next to the game and a message shows where. Attach them to an [issue](https://github.com/JotaJazz/CoD-1.5x/issues). Nothing is uploaded. |
| **Leaner** | Unused code from the original client removed, including a string compare that ran on every audio call. |

### 📦 Install without patching the game
The original release shipped a modified `CoDMP.exe`. This fork installs as `mss32.dll` next to the **unmodified** game, the same approach used by [CoD2x](https://github.com/callofduty2x/CoD2x). The same DLL also upgrades the United Offensive exes, see below.

### 🎯 Singleplayer
`CoDSP.exe` (1.3, retail or Steam) also gets the native resolution and desktop refresh rate, raw mouse input (`m_rawinput`), High-DPI awareness, cinematics on wide screens, working Alt+Tab and a brightness (`r_gamma`) that applies on Windows 10/11. The rest of the features are multiplayer only.

**Join from a server browser with Steam.** Steam's Call of Duty starts `CoDSP.exe` from the command line, and its DRM closes a `CoDMP.exe` that Steam did not start ("Failed to find Steam."). When `CoDSP.exe` gets `+connect` (`steam -applaunch 2620 +connect host:port`), it starts `CoDMP.exe` with the same arguments and waits, without a window, until it quits. United Offensive works the same way: `steam -applaunch 2640 +connect host:port` runs `CoDUOMP.exe`.

### 🪖 United Offensive
The expansion is installed in the same folder and loads the same `mss32.dll`, so it is upgraded too, with no extra step.

**Multiplayer (`CoDUOMP.exe` 1.51):** the CoD 1.5x menu, native resolution (`r_mode 10` in the console) and desktop refresh rate, raw mouse input, High-DPI awareness, working Alt+Tab and brightness, Hor+ FOV, the widescreen HUD (corners and lagometer) and menus, official game DLLs only, safe and HTTPS server downloads, chat time, console history (`uo\console_history.txt`) and Tab, the 128-favorites fix, no flickering when loading a map, the server FOV limits and the update check (`/update`; the notice is shown in the console). Not in UO yet: the backup master server, the update popup in the menu and Discord.

**Singleplayer (`CoDUOSP.exe` 1.41):** what `CoDSP.exe` gets: native resolution and refresh rate, raw mouse input, High-DPI awareness, working Alt+Tab and brightness.

### 🎮 Kept from CoDExtended 1.5x
- FPS counter (`cg_xui_fps`, `cg_xui_fps_x`, `cg_xui_fps_y`)
- Discord Rich Presence (server, map, gametype, players), now with a logo
- Unlocked `cg_fov`, `cg_thirdperson`, `cg_thirdpersonangle`
- Server-controlled FOV limits (`sv_fov_min` / `sv_fov_max`) and jump slowdown (`jump_slowdownEnable 0`)
- Alt-tab / minimize fix, no flickering when loading a map, no "too many visible models" spam, more hunk memory

---

## 📥 Install

You need an original, legitimately purchased copy of Call of Duty patched to **1.5**.

1. Extract **`install.bat`** and **`cod15x.dll`** from the release zip into your Call of Duty folder.
2. Double-click **`install.bat`** and choose **1 - Install / update**.
3. Start multiplayer: the bottom-right corner shows **1.5x 2054**.

Already on 2046 or newer? When a new release is out, type `/update` in the console and restart the game. From 2047 on, just answer **Yes** in the main menu: the game restarts by itself.

The script renames your original Miles `mss32.dll` to `mss32_original.dll` and installs CoD 1.5x as `mss32.dll`. It asks for administrator rights when the game is under Program Files. Run it again to update, or choose **2 - Uninstall** to restore the original files.

```
Call of Duty\
├── CoDMP.exe              (unmodified)
├── mss32.dll              ← CoD 1.5x
└── mss32_original.dll     ← your original Miles mss32.dll
```

<details>
<summary>Manual install</summary>

Rename `mss32.dll` to `mss32_original.dll`, then copy `cod15x.dll` into the folder as `mss32.dll`. To uninstall, delete `mss32.dll` and rename `mss32_original.dll` back.
</details>

> Upgrading from the original release (`CoDMP.exe` + `cod5x.dll`)? Restore your original `CoDMP.exe` first.

## ⚙️ Settings

| Command / cvar | Default | Description |
|---|---|---|
| `r_mode 10` | | Native desktop resolution (shown in the Video menu). `r_mode 11` is the same. |
| `cg_widescreenfov` | `1` | Hor+ FOV on widescreen. `0` = stock behaviour. |
| `cg_widescreenhud` | `1` | HUD keeps 4:3 proportions on widescreen, with compass/stance and weapon/ammo/health in the screen corners. `2` = all in the centered 4:3 area. `0` = stretched (stock). |
| `ui_widescreen` | `1` | Menus keep 4:3 proportions on widescreen. `0` = stretched (stock). |
| `/update` | | Download and install the latest release. Restarts the game from the main menu; during a match it is used after a restart. |
| `m_rawinput` | `1` | Raw mouse input. `0` = Windows cursor (pointer speed and acceleration apply). |
| `r_borderless` | `0` | `1` = borderless window at native resolution. |
| `r_gamma` | `1` | Brightness, in borderless too. `r_ignorehwgamma 1` leaves the brightness of the monitor alone. |
| `cl_wwwDownload` | `1` | Server downloads over HTTP/HTTPS when the server offers them. `0` = always from the game server. |
| `cg_xui_fps` | `1` | FPS counter; position with `cg_xui_fps_x` / `cg_xui_fps_y`. |
| `cl_allowCustomDlls` | `0` | `1` = allow non-official cgame/ui/game DLLs. Only for servers you trust. |
| `/cod15x` | | Open the CoD 1.5x settings page. |
| `r_refreshRate` | `0` | Refresh rate in fullscreen, in Hz, saved. `0` = automatic (the desktop rate in native modes). Used after `/vid_restart`. |
| `r_displayRefresh` | auto | The engine's own setting, not saved. Used when `r_refreshRate` is `0`. |
| `cl_masterServer2` | `master.cod.pm` | Second master for the server list (`host` or `host:port`). `""` = off. |
| `cg_chattime` | `1` | Time in front of chat messages. |
| `cl_updatecheck` | `1` | Check GitHub for a newer release at startup. `0` = never connect. |

Example:
```
/r_mode 10
/r_borderless 1
/vid_restart
```

## 🔧 Building from source

Visual Studio 2019 or newer with the **Desktop development with C++** workload (v142 toolset):

```
MSBuild cod5x.vcxproj /p:Configuration=Release /p:Platform=Win32
```

The sources are in `src/`. Output: `Release/mss32.dll` (shipped as `cod15x.dll` in the release zip, see `install.bat`).

Tests: `tests\run_tests.bat` from a Visual Studio x86 developer prompt. Every push is built and tested by GitHub Actions; pushing a `vNNNN` tag that matches `src/version.h` creates a draft release with the zip. Old installs with a patched `CoDMP.exe` importing `cod5x.dll` still work if the file is named `cod5x.dll`.

## 🙏 Credits

- [xtnded / CoDExtended](https://github.com/xtnded/codextended-client-1.5): the original 1.5x client ([forum](http://xtnded.org), [Discord](http://discord.cod1x.eu))
- [CoD4x](https://github.com/callofduty4x/CoD4x_Client_pub): Discord Rich Presence reference
- [CoD2x](https://github.com/callofduty2x/CoD2x): the mss32 install approach

## ⚠️ Disclaimer

Unofficial, community-made modification, provided "as is" without warranty. Not affiliated with Activision or Infinity Ward. The Miles Sound System DLL is not included: you use the one from your own game.

## 📜 License

GNU General Public License v3.0 or later, as the original project. See [LICENSE](LICENSE).
