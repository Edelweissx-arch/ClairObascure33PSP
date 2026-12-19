# Clair Obscur: Expedition 33 — PSP Demake

A fan-made **2.5D chibi pixel-art demake** of *Clair Obscur: Expedition 33*,
built for the **Sony PlayStation Portable (PSP)** using the open-source **PSPSDK**.

> **Status: Stage 1 of 10.**
> Stage 1 builds a fully working, standalone boot shell: GU renderer, embedded
> 8x8 pixel font, animated paint petals, palette cycling and an FPS counter.
> Game modules (battle, world, dialog, save, audio) are added in Stages 2–9.

---

## 1. What is this project?

| Feature | Implementation |
|---|---|
| Resolution | 480 x 272 (native PSP screen) |
| Art style | 2.5D pixel art, chibi proportions (1 : 2.5) |
| Battle system | Turn-based + Active Time parry window (0.3 s) |
| Painting mechanic | 8 x 6 battle grid, paint tiles for damage / buffs |
| World | Hub-and-node map (Valhalla Knights style) |
| Dialog | Portrait-based text boxes (Persona 3 Portable style) |
| Music | 8-bit chiptune, VAG / AT3 playback |
| Save | Official PSP `savedata` utility |
| Language | **All in-game text is English** |

**Legal note:** this is a non-commercial fan project. The repository contains
**only original placeholder assets**. No copyrighted art, music, code or data
from the original game is included or distributed. You must supply your own
original assets. *Clair Obscur: Expedition 33* is a trademark of its owners;
this project is not affiliated with or endorsed by them.

---

## 2. What you need

### Option A — Build on your PC

| OS | Toolchain |
|---|---|
| Windows | **Minimalist PSPSDK** (devkitPSP) or **PSPSDK via WSL** |
| Linux | `pspsdk` built from source, or your distro package |
| macOS | `pspsdk` via Homebrew tap / built from source |

You also need:
- `make` (GNU Make)
- `python3` (only for the asset converter, Stage 9)
- A PSP with **custom firmware (PRO / ME / LME 6.60 or 6.61)**, **or** the
  **PPSSPP** emulator for testing (recommended for beginners).

### Option B — Build on GitHub (no installation at all)

See section **BUILD ON GITHUB** (added at Stage 10). GitHub Actions compiles the
EBOOT for you in the cloud and you just download the file.

---

## 3. Installing PSPSDK

### 3.1 Windows (easiest path)

1. Download **Minimalist PSPSDK** (also called *devkitPSP* / *PSPSDK 0.15*
   installer) from a trusted homebrew mirror.
2. Install it to a path **without spaces**, for example `C:\pspsdk`.
3. The installer adds `C:\pspsdk\bin` to your `PATH`.
4. Open **cmd** (Press `Win + R`, type `cmd`, press Enter) and verify:

```bat
psp-config --pspsdk-path
psp-gcc --version
```

Both commands must print something. If you see
`'psp-config' is not recognized`, add `C:\pspsdk\bin` to `PATH` manually:
`Start → Edit environment variables → Path → New → C:\pspsdk\bin`,
then **reopen cmd**.

### 3.2 Linux (Ubuntu / Debian / WSL)

```bash
sudo apt update
sudo apt install -y build-essential git make autoconf automake bison flex \
                    libncurses-dev libreadline-dev libusb-dev zlib1g-dev \
                    libgmp-dev libmpfr-dev libmpc-dev texinfo python3

git clone https://github.com/pspdev/psptoolchain.git
cd psptoolchain
export PSPDEV=/usr/local/pspdev
export PATH=$PATH:$PSPDEV/bin
sudo -E ./toolchain-sudo.sh
```

Add these two lines to the end of `~/.bashrc`, then reopen the terminal:

```bash
export PSPDEV=/usr/local/pspdev
export PATH=$PATH:$PSPDEV/bin
```

Verify:

```bash
psp-config --pspsdk-path
```

### 3.3 macOS

```bash
xcode-select --install
brew install make autoconf automake libusb gmp mpfr libmpc texinfo python3

git clone https://github.com/pspdev/psptoolchain.git
cd psptoolchain
export PSPDEV=$HOME/pspdev
export PATH=$PATH:$PSPDEV/bin
./toolchain.sh
```

Add to `~/.zshrc`:

```bash
export PSPDEV=$HOME/pspdev
export PATH=$PATH:$PSPDEV/bin
```

---

## 4. Project layout

```
clair-obscur-psp/
├── Makefile              build script
├── README.md             this file
├── .github/workflows/    cloud build (Stage 10)
├── src/
│   ├── main.c            entry point + main loop
│   ├── game/             game states, scene manager
│   ├── graphics/         GU renderer, sprites, tilemaps
│   ├── audio/            VAG music + SFX
│   ├── input/            PSP button handling
│   ├── battle/           Active Time battle, 8x6 paint grid, combatants
│   ├── world/            hub map, NPCs, merchants, gestrals
│   ├── ui/               menus, dialog boxes, HUD
│   ├── save/             PSP savedata
│   └── utils/            memory + 2.5D math
├── assets/
│   ├── sprites/          PNG sources (converted by tools/convert_assets.py)
│   ├── tilemaps/         tile sheets
│   ├── audio/            VAG / AT3 files
│   └── data/             enemies.json, items.json, quests.json
└── tools/convert_assets.py
```

---

## 5. Build step by step (beginner friendly)

### Step 1 — Get the code into a folder

Create a folder, for example `C:\psp\clair-obscur-psp` (Windows) or
`~/psp/clair-obscur-psp` (Linux/macOS), and place all project files inside it,
keeping the folder structure exactly as shown above.

### Step 2 — Open a terminal in that folder

Windows:
```bat
cd C:\psp\clair-obscur-psp
```

Linux / macOS:
```bash
cd ~/psp/clair-obscur-psp
```

### Step 3 — Build

```bash
make
```

You should see compiler lines and finally something like:

```
psp-gcc ... -o clair_obscur.elf
psp-strip clair_obscur.elf -o strip.elf
psp-fixup-imports strip.elf
mksfo 'Clair Obscur Expedition 33' PARAM.SFO
pack-pbp EBOOT.PBP PARAM.SFO NULL NULL NULL NULL NULL strip.elf NULL
```

### Step 4 — Check the result

The file **`EBOOT.PBP`** must now exist in the project root.
That single file is the whole game.

### Step 5 — Clean rebuild if something looks wrong

```bash
make rebuild
```

---

## 6. Running the game

### 6.1 On PPSSPP (recommended for testing)

1. Install **PPSSPP** (Windows / Linux / macOS / Android).
2. Copy `EBOOT.PBP` into a folder, e.g. `PPSSPP/GAME/CLAIR33/EBOOT.PBP`.
3. In PPSSPP: **Games → navigate to that folder → click the game icon**.
4. Recommended PPSSPP settings: Backend = OpenGL/Vulkan, Rendering resolution
   = **1x PSP**, Frame skipping = **Off**, Texture scaling = **Off**
   (pixel art must stay crisp).

### 6.2 On a real PSP

1. Your PSP must run **custom firmware** (PRO / ME / LME, 6.60 or 6.61).
2. Connect the PSP by USB, enable **USB Connection** in the XMB.
3. Copy the file to:
   ```
   ms0:/PSP/GAME/CLAIR33/EBOOT.PBP
   ```
   (create the `CLAIR33` folder yourself).
4. Disconnect USB. On the PSP: **Game → Memory Stick → Clair Obscur
   Expedition 33**.

---

## 7. Controls (Stage 1 boot shell)

| Button | Action |
|---|---|
| **Cross (X)** | Title screen → System info screen |
| **Circle (O)** | System info → Title screen / Title → Quit |
| **Triangle** | Cycle the chiaroscuro colour palette |
| **Start** | Return to the title screen |
| **HOME** | PSP system menu (quits the game safely) |

The boot shell shows: animated falling paint petals, a gradient background,
the game title in the embedded pixel font, a live FPS counter and a frame
counter. If you can see it, **your toolchain works** and every later stage will
build too.

---

## 8. How the stages fit together

`src/main.c` contains a compile-time switch:

```c
#ifdef CO_MODULES_READY
    /* real game modules are called here */
#else
    /* standalone Stage 1 boot shell */
#endif
```

- **Stages 1–9:** the switch is OFF. `main.c` runs the boot shell.
  Every new module you drop into `src/` is compiled automatically by the
  Makefile (`wildcard`), so `make` keeps working after every stage.
- **Stage 10:** you uncomment **one line** in the Makefile:
  ```make
  CFLAGS += -DCO_MODULES_READY
  ```
  and the real game loop takes over. No manual code editing is required.

### Module API contract used by `main.c`

These functions will be provided by the later stages and are the only symbols
`main.c` depends on:

```
renderer_init(void)            renderer_begin_frame(void)   renderer_end_frame(void)
input_handler_init(void)       input_handler_update(void)
audio_manager_init(void)       save_system_init(void)
game_state_init(void)
scene_manager_init(void)       scene_manager_update(void)   scene_manager_render(void)
```

---

## 9. Troubleshooting

| Error message | Cause | Fix |
|---|---|---|
| `'psp-config' is not recognized` / `command not found` | PSPSDK not in PATH | Add `<pspsdk>/bin` to PATH, reopen the terminal |
| `Makefile:XX: .../lib/build.mak: No such file` | `psp-config` returns nothing | PSPSDK is not installed correctly; reinstall |
| `make: *** No rule to make target` | Wrong working directory | `cd` into the folder that contains `Makefile` |
| `undefined reference to 'sceGu...'` | Missing library | Already handled by `LIBS` in the Makefile — do not edit it |
| `relocation truncated to fit: R_MIPS_GPREL16` | Missing `-G0` | Keep `-G0` in `CFLAGS` (already set) |
| Game shows a black screen on PPSSPP | Rendering resolution / upscaling | Set rendering resolution to 1x PSP, disable texture scaling |
| `The game could not be started (80020148)` on real PSP | Stock firmware | Install PRO/ME/LME custom firmware |
| EBOOT builds but is huge | Debug symbols | Normal; `psp-strip` already runs in `build.mak` |

If you get a compile error, copy the **full error text** and ask for a fix —
you will receive a complete corrected file, not a fragment.

---

## 10. Assets

The game ships with **procedurally generated placeholder graphics** so it runs
with zero external files. To use your own art:

1. Put PNG files into `assets/sprites/` and `assets/tilemaps/`.
2. Put VAG/AT3 files into `assets/audio/`.
3. Run the converter (available from Stage 9):
   ```bash
   python3 tools/convert_assets.py
   ```

Sprite guidelines: chibi characters **32x44 px** (world) and **56x72 px**
(battle), head = 2.5 heads total height, 16-colour palettes, no anti-aliasing.

---

## 11. Roadmap

- [x] **Stage 1** — Makefile, README, `main.c` boot shell
- [ ] Stage 2 — `game_state`, `scene_manager`
- [ ] Stage 3 — `renderer`, `sprite`, `tilemap`
- [ ] Stage 4 — `audio_manager`, `input_handler`
- [ ] Stage 5 — `battle_system`, `battle_grid`, `combatant`
- [ ] Stage 6 — `world_map`, `npc`, `merchant`
- [ ] Stage 7 — `menu`, `dialog`, `hud`
- [ ] Stage 8 — `save_system`, `memory`, `math_utils`
- [ ] Stage 9 — `convert_assets.py`, JSON data
- [ ] Stage 10 — GitHub Actions cloud build

---

## 12. License

Source code: MIT (fan project).
No original game assets are included. All rights to *Clair Obscur:
Expedition 33* belong to Sandfall Interactive / Kepler Interactive.