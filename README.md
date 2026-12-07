# 7zCTUI (v1.0)

A lightweight, fast terminal user interface (TUI) for browsing directories and listing, extracting, or creating archives with `7z`, written in C using `ncurses`.

Developed by **[Dev.thehoodedman](https://github.com/devthehoodedman)**.

> *Disclaimer: 7zCTUI is an independent open-source terminal wrapper around the `7z` command-line tool and is not affiliated with 7-Zip or Igor Pavlov.*

---

## Features

- **Fast terminal navigation:** Browse folders with keyboard shortcuts (`Up`/`Down`, `PageUp`/`PageDown`, `Enter`, `Backspace`, `M` for Home).
- **Archive operations via `7z`:**
  - `Enter` on an archive lists its contents (`7z l`).
  - `X` extracts the selected archive (`7z x`) with optional password input.
  - `A` compresses the selected file or directory (`7z a`) into `.7z` or `.zip` with optional password protection.
- **Filtering & visibility toggles:**
  - `F` cycles through `All`, `Archives`, `ZIP`, and `7Z`.
  - `H` toggles hidden dotfiles.
  - `R` reloads the current directory.
- **Color-coded file types:** Folders (cyan), `.zip` (blue), `.7z` (green), `.rar` (red), `.tar`/`.tar.xz` (yellow), and `.gz`/`.tgz`/`.bz2`/`.xz` (magenta).

---

## Install via `.deb` (Debian, Ubuntu, Linux Mint, Pop!_OS, MX Linux, etc.)

Download `7zctui_1.0_amd64.deb` from Releases (or build it yourself below).

### Option A: Terminal (`apt`)

```bash
sudo apt update
sudo apt install ./7zctui_1.0_amd64.deb
```

### Option B: Graphical Software Manager (KDE Discover, GDebi, Mint Install, etc.)

Double-click `7zctui_1.0_amd64.deb` (or open it with **Discover** / **GDebi**) and click **Install**.

`apt` / your software manager automatically installs `libncursesw6`, `libtinfo6`, and `p7zip-full` (or `7zip`), registers the desktop launcher, icon, and AppStream metadata, and makes `7zctui` available from both your terminal and application menu.

---

## Build from Source

### 1. Install dependencies

On Debian / Ubuntu / Linux Mint:

```bash
sudo apt update
sudo apt install build-essential libncurses-dev p7zip-full
```

### 2. Compile & run

```bash
make
./7zctui
```

### 3. Build the `.deb` package

```bash
chmod +x build_deb.sh
./build_deb.sh
```

The generated package is saved to `out/7zctui_1.0_<arch>.deb`.

---

## Keybindings

| Key | Action |
| :--- | :--- |
| `Up` / `Down` | Move selection |
| `PageUp` / `PageDown` | Scroll page |
| `Enter` | Open directory or list archive contents |
| `Backspace` | Go to parent directory |
| `M` | Jump to `$HOME` |
| `F` | Cycle filter (`All` → `Archives` → `ZIP` → `7Z`) |
| `H` | Show / hide hidden files |
| `X` | Extract selected archive |
| `A` | Create `.7z` or `.zip` archive from selection |
| `R` | Reload directory |
| `Q` | Quit |

---

## License

MIT License — see [LICENSE](LICENSE) for details.
