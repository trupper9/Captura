<div align="center">

<img src="docs/media/icon.png" alt="Captura icon" width="96">

# Captura

**Quick screenshots for Windows: press Print Screen, pick the area and you are done.**<br>
C++20 · WinUI 3 · Direct2D · DirectComposition

[![Latest release](https://img.shields.io/github/v/release/trupper9/Captura?label=release&color=2563eb)](https://github.com/trupper9/Captura/releases/latest)
[![Build](https://github.com/trupper9/Captura/actions/workflows/release.yml/badge.svg)](https://github.com/trupper9/Captura/actions/workflows/release.yml)
![Windows 10/11](https://img.shields.io/badge/Windows-10%20%7C%2011-0078D4)
![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C)

[**⬇ Download the installer**](https://github.com/trupper9/Captura/releases/latest/download/CapturaApp-win-Setup.exe)
&nbsp;·&nbsp;
[All releases](https://github.com/trupper9/Captura/releases)

<br>

<img src="docs/media/hero.svg" alt="The screen dims, an area is selected and the framed thumbnail flies to the bottom-right corner" width="860">

</div>

---

> [!NOTE]
> The app's interface is in Portuguese for now. This README uses English names for the options, with
> the on-screen label in parentheses where it helps you find it.

## ✨ What it does

<table>
<tr>
<td width="50%" valign="top">

### 🖱️ Select and release
Print Screen freezes every monitor. Drag to pick the area; the size in pixels shows up next to it.
**Esc** or the right button cancels.

</td>
<td width="50%" valign="top">

### 📋 Already copied
The moment you release the mouse, the screenshot is on the clipboard. Just paste it with **Ctrl+V**
in any program.

</td>
</tr>
<tr>
<td valign="top">

### 🖼️ Thumbnail in the corner
The image flies to the bottom-right corner, with a frame and a shadow, and stays there for as many
seconds as you choose. Hover over it and it waits.

</td>
<td valign="top">

### 🧲 Drag it anywhere
Drag the thumbnail into Discord, the browser, Word or a folder: it goes as a PNG file. One click
opens the image.

</td>
</tr>
<tr>
<td valign="top">

### 🎬 20 animations
10 ways to come in and 10 ways to leave, or a random pick on every screenshot. The **Test**
(*Testar*) button shows each one on the spot.

</td>
<td valign="top">

### ⚡ Truly lightweight
Everything is composited by the graphics card. Moving the mouse copies no pixels, and the animations
follow your monitor's refresh rate.

</td>
</tr>
</table>

### 🎞️ Record a GIF
**Alt + Shift + G** opens the same area selection, but records instead of taking a picture. A red frame
and a small bar with the time and a **Stop** (*Parar*) button show while it records; neither ends up
in the GIF. Press the shortcut again, click **Stop** or click the tray icon to finish: the GIF is saved,
copied as a file (paste it into Discord, WhatsApp or a folder) and plays in the corner thumbnail,
ready to drag. By default it records at 20 frames per second with the maximum quality: 256 colors per
frame with dithering, and frames that did not change are merged so the file stays small.

## 🚀 Getting started

1. Download and open [**CapturaApp-win-Setup.exe**](https://github.com/trupper9/Captura/releases/latest/download/CapturaApp-win-Setup.exe). It installs in seconds, without asking for
   administrator rights, creates the Start menu shortcut and opens Captura in the tray, next to the clock.
2. Press **Print Screen** (or **Ctrl + Alt + S**) and drag over the area you want to capture.
3. Paste it wherever you want, or drag the thumbnail from the corner.

> [!TIP]
> In **Settings** (right-click the tray icon, or open Captura again) you can turn on
> **Start with Windows** (*Iniciar com o Windows*).

The installed version **updates itself**: on startup and every 6 hours Captura looks for a new version on
GitHub and lets you know with a balloon in the tray. One click on the notice (or on **Settings →
Updates**) downloads only what changed and restarts Captura on the new version.

Prefer not to install? Use [**CapturaApp-win-Portable.zip**](https://github.com/trupper9/Captura/releases/latest/download/CapturaApp-win-Portable.zip):
extract it into a folder and open `Captura.exe`. To uninstall, use **Windows Settings → Apps →
Installed apps → Captura**; your settings and saved screenshots stay.

## ⌨️ Shortcuts

| Action | How |
|---|---|
| Capture | **Print Screen**, **Ctrl + Alt + S** (configurable) or click the tray icon |
| Record a GIF | **Alt + Shift + G** (configurable); the same shortcut, **Stop** or the tray icon finishes it |
| Cancel the selection | **Esc** or right button |
| Open the image | Click the thumbnail |
| Take it to another program | Drag the thumbnail |
| Dismiss the thumbnail | Right-click it |
| Settings | Right-click the tray icon, or open Captura again |
| Quit | Right-click the tray icon → Quit (*Sair*) |

**Win + Print Screen** and **Alt + Print Screen** stay with Windows.

## 🎬 Animations

<table>
<tr>
<th>In</th>
<th>Out</th>
</tr>
<tr>
<td valign="top">

- **Smooth flight**: leaves fast and arrives slowly
- **Spring**: the size overshoots and comes back
- **Arc**: curves along the way
- **Shrink and slide**: shrinks in place and slides
- **Spin**: a full turn in flight
- **Tossed photo**: tilts and settles with a wobble
- **Jump**: rises and drops into the corner
- **Bounce**: arrives and bounces three times
- **Appear in the corner**: shows up growing
- **Card flip**: flips halfway there

</td>
<td valign="top">

- **Slide right**: pulls back and shoots off
- **Fade**: disappears little by little
- **Shrink**: swells slightly and vanishes
- **Fall**: drops spinning off the bottom edge
- **Rise**: pulls back and leaves through the top edge
- **Slide down**: goes down past the edge
- **Spin**: turns while it shrinks
- **Pop**: swells and pops
- **Card flip**: turns sideways and disappears
- **Throw**: tossed upward, spinning

</td>
</tr>
</table>

## ⚙️ Settings

| Option | Default |
|---|---|
| Shortcut | Ctrl + Alt + S |
| Use the Print Screen key | on |
| Seconds the thumbnail stays in the corner | 5 |
| In and out animation | Smooth flight · Slide right |
| Save every screenshot to a folder | on, in `Pictures\Captura` |
| Start with Windows | off |
| Theme | same as Windows (light or dark) |
| Acrylic glass and background opacity | on, 30% |
| Check for updates automatically | on |
| GIF shortcut | Alt + Shift + G |
| GIF quality | Maximum (256 colors with dithering) |
| GIF frames per second | 20 (from 5 to 50) |
| GIF size | 100% of the area (down to 25%) |
| GIF maximum length | 30 seconds (up to 5 minutes) |
| Show the cursor and loop the GIF | on |
| Play the GIF in the corner thumbnail | on |

The Settings window is built with WinUI 3, in the same style as
[Downloader](https://github.com/trupper9/Downloader): acrylic glass, side menu and cards. The shortcut
is recorded by pressing the combination, and it can use the **Win** key. Settings are stored in
`%APPDATA%\Captura\settings.ini`.

## 🧩 Conflicts with the Print Screen key

Windows does not tell which program registered a shortcut, so Captura checks what can be checked:

- **Windows Snipping Tool**: if the option *"Use the Print Screen key to open screen capture"* is on,
  Settings shows a button that opens the exact Windows page where you turn it off. Even when it is on,
  Captura gets the key first.
- **Other screenshot apps** (Lightshot, ShareX, Greenshot, Snagit, PicPick, Flameshot, Gyazo): if one
  of them is running, Captura warns you on startup, because it may grab the key first.
- **Shortcut already taken**: when you save the Settings, the chosen shortcut is tested right away.

## 🛠️ Building

You need **Visual Studio 2022 or 2026** with the *Desktop development with C++* workload. Open
`Captura.sln` in Visual Studio or build from the terminal:

```powershell
pwsh scripts/build.ps1 -Test
```

The executable lands in `bin\x64\Release\Captura.exe`. The build uses `/W4 /WX` (no warning is
accepted) and the `/sdl`, `/guard:cf`, CET, ASLR and DEP protections. To run the tests under
AddressSanitizer:

```powershell
pwsh scripts/build.ps1 -Configuration Debug -Sanitize -Test
```

CI also checks the code rules before building (no `else` and no ternary, and blank lines between
blocks):

```powershell
python scripts/style/no_else.py src tests
python scripts/style/spacing.py --check src tests
```

<details>
<summary><b>How the code is organized</b></summary>

<br>

| Folder | What is in it |
|---|---|
| `src/Core` | Testable library: animations, screen capture and cropping, PNG, GIF recording and playback, clipboard, GPU, settings |
| `src/App` | The application: tray, shortcuts, selection, thumbnail and the WinUI 3 settings window |
| `tests` | Unit tests, which also run under AddressSanitizer |
| `build/Cpp.props` | Compiler flags shared by the projects |
| `third_party/velopack` | Installer and update library ([Velopack](https://velopack.io), MIT license) |

Animations are data: each one is a recipe of tracks (position, scale, rotation and opacity) in
`src/Core/PopupMotion.cpp`, executed by the Windows compositor.

</details>

## 📦 Releases

Every push to `main` builds and runs the tests. When the commits call for a new version
([Conventional Commits](https://www.conventionalcommits.org/en/)), GitHub Actions creates the tag and
publishes the release on its own:

| Commit | Version |
|---|---|
| `feat: ...` | 1.**1**.0 |
| `fix: ...`, `perf: ...`, `refactor: ...` | 1.0.**1** |
| `feat!: ...` or `BREAKING CHANGE` | **2**.0.0 |

Each release ships the installer (`CapturaApp-win-Setup.exe`), the portable version
(`CapturaApp-win-Portable.zip`), the update packages and `SHA256SUMS.txt` to verify the files. The
installer is generated by [Velopack](https://velopack.io).
