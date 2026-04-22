# STUPA Engine — Build Guide

A complete guide to building STUPA Engine using CMake on **Windows** and **Linux**.

---

## Table of Contents

- [Prerequisites](#prerequisites)
  - [Windows](#windows-prerequisites)
  - [Linux](#linux-prerequisites)
- [Step 1 — Install Dependencies](#step-1--install-dependencies)
- [Step 2 — Configure with CMake](#step-2--configure-with-cmake)
  - [Build Targets](#build-targets)
  - [Windows](#windows-configure)
  - [Linux](#linux-configure)
- [Step 3 — Compile](#step-3--compile)
- [Running the Output](#running-the-output)
- [CMake Options Reference](#cmake-options-reference)
- [Adding Game Scripts](#adding-game-scripts)
- [Build Configurations](#build-configurations)
- [Troubleshooting](#troubleshooting)

---

## Prerequisites

### Windows Prerequisites

| Tool | Version | Download |
|------|---------|----------|
| CMake | 3.20+ | https://cmake.org/download |
| Git | Any recent | https://git-scm.com |
| A C++17 compiler | — | See options below |
| PowerShell | 5.1+ | Included in Windows 10/11 |

**Compiler options (pick one):**

- **LLVM/MinGW** (recommended — matches original build scripts)
  Install via winget:
  ```powershell
  winget install MartinStorsjo.LLVM-MinGW.UCRT
  ```
  Then add the `bin/` folder to your `PATH`.

- **Visual Studio 2022** with the *Desktop development with C++* workload — includes MSVC and Ninja.

- **MSYS2 / MinGW-w64**
  ```
  pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-cmake
  ```

> **Tip:** After installing any compiler, open a new terminal and verify with `g++ --version` or `cl` (MSVC).

---

### Linux Prerequisites

Install the required packages with your distro's package manager.

**Ubuntu / Debian:**
```bash
sudo apt update
sudo apt install -y \
    build-essential \
    cmake \
    git \
    libgl1-mesa-dev \
    libx11-dev \
    libxrandr-dev \
    libxinerama-dev \
    libxcursor-dev \
    libxi-dev \
    libssl-dev \
    pkg-config
```

**Fedora / RHEL / CentOS:**
```bash
sudo dnf install -y \
    gcc-c++ \
    cmake \
    git \
    mesa-libGL-devel \
    libX11-devel \
    libXrandr-devel \
    libXinerama-devel \
    libXcursor-devel \
    libXi-devel \
    openssl-devel
```

**Arch Linux:**
```bash
sudo pacman -S --needed \
    base-devel \
    cmake \
    git \
    mesa \
    libx11 \
    libxrandr \
    libxinerama \
    libxcursor \
    libxi \
    openssl
```

---

## Step 1 — Install Dependencies

STUPA uses a setup script to clone and build all external libraries into the `External/` folder. Run this **once** from the root of the project.

### Windows (PowerShell)

```powershell
# Allow running local scripts if needed (run once as administrator)
Set-ExecutionPolicy -Scope CurrentUser -ExecutionPolicy RemoteSigned

# Run the setup script
.\setup_deps.ps1
```

Optional flags:
```powershell
.\setup_deps.ps1 -SkipBullet    # Skip Bullet3 physics
.\setup_deps.ps1 -SkipAssimp    # Skip Assimp model loader
.\setup_deps.ps1 -SkipGlfw      # Skip GLFW (if you provide your own)
.\setup_deps.ps1 -SkipOpenSSL   # Skip OpenSSL
.\setup_deps.ps1 -Help          # Show all options
```

### Linux / WSL / Git Bash

```bash
chmod +x setup_deps.sh
./setup_deps.sh
```

Optional flags:
```bash
./setup_deps.sh --skip-bullet
./setup_deps.sh --skip-assimp
./setup_deps.sh --skip-glfw
./setup_deps.sh --skip-openssl
./setup_deps.sh --help
```

> **Note:** The setup script is idempotent — re-running it will skip anything already built.

---

## Step 2 — Configure with CMake

### Build Targets

| Target | Flag | Output file |
|--------|------|-------------|
| Editor | `-DSTUPA_BUILD_EDITOR=ON` | `windows_build/main.exe` / `linux_build/main` |
| Game | `-DSTUPA_BUILD_GAME=ON` | `windows_build/game.exe` / `linux_build/game` |

Both can be enabled at the same time.

---

### Windows Configure

Open **PowerShell** (or a *Developer Command Prompt* if using MSVC) in the project root.

**Editor only:**
```powershell
mkdir build
cd build
cmake .. -DSTUPA_BUILD_EDITOR=ON -DSTUPA_BUILD_GAME=OFF -DCMAKE_BUILD_TYPE=Release
```

**Game only:**
```powershell
mkdir build
cd build
cmake .. `
    -DSTUPA_BUILD_GAME=ON `
    -DSTUPA_BUILD_EDITOR=OFF `
    -DCMAKE_BUILD_TYPE=Release `
    -DSTUPA_GAME_SCENE="..\Scenes\game.json"
```

**Both at once:**
```powershell
mkdir build
cd build
cmake .. -DSTUPA_BUILD_EDITOR=ON -DSTUPA_BUILD_GAME=ON -DCMAKE_BUILD_TYPE=Release
```

**Using MinGW/LLVM instead of MSVC** (add `-G` to select the generator):
```powershell
cmake .. -G "MinGW Makefiles" -DSTUPA_BUILD_EDITOR=ON -DCMAKE_BUILD_TYPE=Release
```

---

### Linux Configure

Open a terminal in the project root.

**Editor only:**
```bash
mkdir -p build && cd build
cmake .. -DSTUPA_BUILD_EDITOR=ON -DSTUPA_BUILD_GAME=OFF -DCMAKE_BUILD_TYPE=Release
```

**Game only:**
```bash
mkdir -p build && cd build
cmake .. \
    -DSTUPA_BUILD_GAME=ON \
    -DSTUPA_BUILD_EDITOR=OFF \
    -DCMAKE_BUILD_TYPE=Release \
    -DSTUPA_GAME_SCENE="../Scenes/game.json"
```

**Both at once:**
```bash
mkdir -p build && cd build
cmake .. -DSTUPA_BUILD_EDITOR=ON -DSTUPA_BUILD_GAME=ON -DCMAKE_BUILD_TYPE=Release
```

**Using Ninja (faster builds):**
```bash
cmake .. -G Ninja -DSTUPA_BUILD_EDITOR=ON -DCMAKE_BUILD_TYPE=Release
```

---

## Step 3 — Compile

Run this from inside the `build/` folder after configuring.

```bash
# Linux / Git Bash
cmake --build . --config Release --parallel

# Windows PowerShell
cmake --build . --config Release --parallel
```

`--parallel` uses all available CPU cores. To use a specific number of cores:
```bash
cmake --build . --config Release --parallel 8
```

---

## Running the Output

Output binaries are placed in `windows_build/` or `linux_build/` depending on platform.

**Windows:**
```powershell
cd ..\windows_build
.\main.exe          # Editor
.\game.exe          # Game
```

**Linux:**
```bash
cd ../linux_build
./main              # Editor
./game              # Game
```

---

## CMake Options Reference

| Option | Default | Description |
|--------|---------|-------------|
| `STUPA_BUILD_EDITOR` | `ON` | Build the editor (`main` / `main.exe`) |
| `STUPA_BUILD_GAME` | `OFF` | Build the game (`game` / `game.exe`) |
| `STUPA_GAME_SCENE` | `../Scenes/game.json` | Path to scene JSON loaded at game startup |
| `CMAKE_BUILD_TYPE` | — | `Release` (optimised) or `Debug` (with debug symbols) |

Set any option by passing `-DOPTION_NAME=VALUE` to the `cmake ..` configure command.

---

## Adding Game Scripts

Game-specific C++ scripts live in `scripts/` and must be registered in `CMakeLists.txt`.

Find the comment block near the bottom of `CMakeLists.txt` inside the **Game target** section:

```cmake
# -------------------------------------------------------------------------
# Game-specific scripts — add your .cpp files here, e.g.:
# target_sources(game PRIVATE ${CMAKE_SOURCE_DIR}/scripts/PlayerController.cpp)
# -------------------------------------------------------------------------
```

Add a `target_sources` line for each script:

```cmake
target_sources(game PRIVATE
    ${CMAKE_SOURCE_DIR}/scripts/PlayerController.cpp
    ${CMAKE_SOURCE_DIR}/scripts/EnemyAI.cpp
    ${CMAKE_SOURCE_DIR}/scripts/InventorySystem.cpp
)
```

To expose scripts in the **editor** too, add the same lines under the `main` target section.

After editing `CMakeLists.txt`, re-run the build — CMake picks up the changes automatically:

```bash
cmake --build . --config Release --parallel
```

> No need to re-run `cmake ..` just to add source files.

---

## Build Configurations

| Config | Flag | Use case |
|--------|------|----------|
| `Release` | `-DCMAKE_BUILD_TYPE=Release` | Distribution / testing |
| `Debug` | `-DCMAKE_BUILD_TYPE=Debug` | Development, attach a debugger |

Debug builds include full symbol information (`-g`) and skip optimisations, making them slower to run but easy to step through in a debugger (GDB, LLDB, or the Visual Studio debugger).

To switch from Release to Debug, delete the `build/` folder and reconfigure:

```bash
rm -rf build
mkdir build && cd build
cmake .. -DSTUPA_BUILD_EDITOR=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build . --parallel
```

---

## Troubleshooting

### `Compiler not found` or `cmake` is not recognised
- Make sure the compiler's `bin/` folder is on your `PATH`.
- On Windows, close and reopen PowerShell after installing a new compiler.
- Verify: `g++ --version` or `cmake --version` in a fresh terminal.

### `library not found: assimp / bullet / glfw`
- Run (or re-run) the setup script: `.\setup_deps.ps1` / `./setup_deps.sh`.
- Check that `External/assimp/lib/`, `External/bullet3-3.25/build3/lib/`, and `lib/` contain `.lib` / `.a` files.

### `OpenSSL not found` on Windows
- Run `.\setup_deps.ps1` — it will attempt vcpkg then winget.
- Or manually install from https://slproweb.com/products/Win32OpenSSL.html and copy `lib/` + `include/` into `External/ssl/`.

### `undefined reference to X11 / GL symbols` on Linux
- Install the dev packages listed in the [Linux Prerequisites](#linux-prerequisites) section.

### CMake picks up the wrong compiler
Force a specific compiler before configuring:
```bash
# Linux
CC=gcc CXX=g++ cmake ..

# Windows (MinGW example)
cmake .. -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++
```

### Build succeeds but `.exe` / binary is missing
- Check the output directory — Windows uses `windows_build/`, Linux uses `linux_build/`.
- Make sure the correct target flag was passed (`-DSTUPA_BUILD_EDITOR=ON` or `-DSTUPA_BUILD_GAME=ON`).

### Incremental builds behave strangely
Delete the `build/` folder and start fresh:
```bash
# Linux
rm -rf build && mkdir build && cd build && cmake .. && cmake --build . --parallel

# Windows PowerShell
Remove-Item -Recurse -Force build; mkdir build; cd build; cmake ..; cmake --build . --config Release --parallel
```
