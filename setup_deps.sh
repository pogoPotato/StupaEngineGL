#!/usr/bin/env bash
# =============================================================================
#  STUPA Engine — Dependency Setup Script
#  Supports: Linux (bash) and Windows (Git Bash / MSYS2 / WSL)
#
#  Usage:
#    chmod +x setup_deps.sh
#    ./setup_deps.sh [--skip-bullet] [--skip-assimp] [--help]
# =============================================================================
set -e

# ---------------------------------------------------------------------------
# Colour helpers (disable on non-tty)
# ---------------------------------------------------------------------------
if [ -t 1 ]; then
    C_RESET='\033[0m'
    C_RED='\033[0;31m'
    C_GREEN='\033[0;32m'
    C_YELLOW='\033[1;33m'
    C_CYAN='\033[0;36m'
    C_GRAY='\033[0;90m'
else
    C_RESET=''; C_RED=''; C_GREEN=''; C_YELLOW=''; C_CYAN=''; C_GRAY=''
fi

info()    { echo -e "${C_CYAN}[INFO]${C_RESET}  $*"; }
ok()      { echo -e "${C_GREEN}[ OK ]${C_RESET}  $*"; }
warn()    { echo -e "${C_YELLOW}[WARN]${C_RESET}  $*"; }
err()     { echo -e "${C_RED}[ERR ]${C_RESET}  $*" >&2; }
section() { echo -e "\n${C_CYAN}======================================${C_RESET}"; \
            echo -e "${C_CYAN}  $*${C_RESET}"; \
            echo -e "${C_CYAN}======================================${C_RESET}"; }

# ---------------------------------------------------------------------------
# Detect platform
# ---------------------------------------------------------------------------
PLATFORM="linux"
case "$(uname -s 2>/dev/null)" in
    MINGW*|MSYS*|CYGWIN*) PLATFORM="windows_git_bash" ;;
    Linux)
        if grep -qi microsoft /proc/version 2>/dev/null; then
            PLATFORM="wsl"
        else
            PLATFORM="linux"
        fi
        ;;
esac

info "Detected platform: $PLATFORM"

# ---------------------------------------------------------------------------
# Argument parsing
# ---------------------------------------------------------------------------
SKIP_BULLET=0
SKIP_ASSIMP=0
SKIP_GLFW=0
SKIP_OPENSSL=0

for arg in "$@"; do
    case "$arg" in
        --skip-bullet)  SKIP_BULLET=1 ;;
        --skip-assimp)  SKIP_ASSIMP=1 ;;
        --skip-glfw)    SKIP_GLFW=1   ;;
        --skip-openssl) SKIP_OPENSSL=1 ;;
        --help|-h)
            echo "Usage: $0 [options]"
            echo ""
            echo "Options:"
            echo "  --skip-bullet   Skip Bullet3 physics"
            echo "  --skip-assimp   Skip Assimp model loader"
            echo "  --skip-glfw     Skip GLFW (system package used instead)"
            echo "  --skip-openssl  Skip OpenSSL"
            echo "  --help          Show this message"
            exit 0
            ;;
        *) warn "Unknown argument: $arg" ;;
    esac
done

# ---------------------------------------------------------------------------
# Locate project root (directory containing this script)
# ---------------------------------------------------------------------------
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
EXT_DIR="$SCRIPT_DIR/External"
LIB_DIR="$SCRIPT_DIR/lib"

mkdir -p "$EXT_DIR" "$LIB_DIR"
info "External dir : $EXT_DIR"
info "Lib dir      : $LIB_DIR"

# ---------------------------------------------------------------------------
# Helper: require a command
# ---------------------------------------------------------------------------
need() {
    if ! command -v "$1" &>/dev/null; then
        err "Required tool not found: $1  →  $2"
        exit 1
    fi
}

need git  "Install git from https://git-scm.com"
need cmake "Install CMake from https://cmake.org"

# ---------------------------------------------------------------------------
# Helper: clone if not already present
# ---------------------------------------------------------------------------
clone_if_missing() {
    local name="$1"
    local url="$2"
    local dest="$3"
    local branch="${4:-}"

    if [ -d "$dest/.git" ]; then
        ok "$name already cloned — skipping"
        return 0
    fi

    info "Cloning $name ..."
    local branch_flag=()
    [ -n "$branch" ] && branch_flag=(--branch "$branch")
    git clone --depth 1 "${branch_flag[@]}" "$url" "$dest"
    ok "$name cloned"
}

# ===========================================================================
#  1. Header-only / source-only libs  (just git clone)
# ===========================================================================
section "Header-only / source-included libraries"

# --- EnTT -------------------------------------------------------------------
clone_if_missing "EnTT" \
    "https://github.com/skypjack/entt.git" \
    "$EXT_DIR/entt"

# --- nlohmann/json ----------------------------------------------------------
clone_if_missing "nlohmann/json" \
    "https://github.com/nlohmann/json.git" \
    "$EXT_DIR/json"

# --- Dear ImGui -------------------------------------------------------------
clone_if_missing "Dear ImGui" \
    "https://github.com/ocornut/imgui.git" \
    "$EXT_DIR/imgui" \
    "docking"

# --- ImGuizmo ---------------------------------------------------------------
clone_if_missing "ImGuizmo" \
    "https://github.com/CedricGuillemet/ImGuizmo.git" \
    "$EXT_DIR/gusmo"

# ===========================================================================
#  2. GLFW
# ===========================================================================
if [ "$SKIP_GLFW" -eq 0 ]; then
    section "GLFW"
    clone_if_missing "GLFW" \
        "https://github.com/glfw/glfw.git" \
        "$EXT_DIR/glfw" \
        "3.4"

    if [ ! -f "$LIB_DIR/libglfw3.a" ] && [ ! -f "$LIB_DIR/glfw3dll.lib" ] && \
       [ ! -f "$LIB_DIR/libglfw3dll.a" ]; then
        info "Building GLFW ..."
        mkdir -p "$EXT_DIR/glfw/build"
        cmake -S "$EXT_DIR/glfw" -B "$EXT_DIR/glfw/build" \
            -DCMAKE_BUILD_TYPE=Release \
            -DGLFW_BUILD_EXAMPLES=OFF \
            -DGLFW_BUILD_TESTS=OFF \
            -DGLFW_BUILD_DOCS=OFF \
            -DBUILD_SHARED_LIBS=ON
        cmake --build "$EXT_DIR/glfw/build" --config Release --parallel

        # Copy the library to lib/
        find "$EXT_DIR/glfw/build" \( -name "*.dll" -o -name "*.so*" \
            -o -name "*.a" -o -name "*.lib" \) \
            -exec cp -v {} "$LIB_DIR/" \;
        ok "GLFW built"
    else
        ok "GLFW library already in lib/"
    fi
fi

# ===========================================================================
#  3. Assimp
# ===========================================================================
if [ "$SKIP_ASSIMP" -eq 0 ]; then
    section "Assimp"
    clone_if_missing "Assimp" \
        "https://github.com/assimp/assimp.git" \
        "$EXT_DIR/assimp" \
        "v5.4.3"

    ASSIMP_LIB_DIR="$EXT_DIR/assimp/lib"
    if [ ! -d "$ASSIMP_LIB_DIR" ] || [ -z "$(ls -A "$ASSIMP_LIB_DIR" 2>/dev/null)" ]; then
        info "Building Assimp (this may take a few minutes) ..."
        mkdir -p "$EXT_DIR/assimp/build"
        cmake -S "$EXT_DIR/assimp" -B "$EXT_DIR/assimp/build" \
            -DCMAKE_BUILD_TYPE=Release \
            -DASSIMP_BUILD_TESTS=OFF \
            -DASSIMP_BUILD_ASSIMP_TOOLS=OFF \
            -DASSIMP_BUILD_SAMPLES=OFF \
            -DLIBRARY_SUFFIX="" \
            -DCMAKE_INSTALL_PREFIX="$EXT_DIR/assimp"
        cmake --build "$EXT_DIR/assimp/build" --config Release --parallel
        cmake --install "$EXT_DIR/assimp/build" --config Release

        ok "Assimp built and installed"
    else
        ok "Assimp library directory already populated — skipping build"
    fi
fi

# ===========================================================================
#  4. Bullet3
# ===========================================================================
if [ "$SKIP_BULLET" -eq 0 ]; then
    section "Bullet3 Physics"

    BULLET_DIR="$EXT_DIR/bullet3-3.25"
    clone_if_missing "Bullet3" \
        "https://github.com/bulletphysics/bullet3.git" \
        "$BULLET_DIR" \
        "3.25"

    BULLET_LIB_DIR="$BULLET_DIR/build3/lib"
    if [ ! -d "$BULLET_LIB_DIR" ] || [ -z "$(ls -A "$BULLET_LIB_DIR" 2>/dev/null)" ]; then
        info "Building Bullet3 ..."
        mkdir -p "$BULLET_DIR/build3"
        cmake -S "$BULLET_DIR" -B "$BULLET_DIR/build3" \
            -DCMAKE_BUILD_TYPE=Release \
            -DBUILD_SHARED_LIBS=OFF \
            -DBUILD_UNIT_TESTS=OFF \
            -DBUILD_CPU_DEMOS=OFF \
            -DBUILD_OPENGL3_DEMOS=OFF \
            -DBUILD_BULLET2_DEMOS=OFF \
            -DINSTALL_LIBS=ON \
            -DCMAKE_INSTALL_PREFIX="$BULLET_DIR/build3"
        cmake --build "$BULLET_DIR/build3" --config Release --parallel
        cmake --install "$BULLET_DIR/build3" --config Release

        ok "Bullet3 built and installed"
    else
        ok "Bullet3 library directory already populated — skipping build"
    fi
fi

# ===========================================================================
#  5. OpenSSL
# ===========================================================================
if [ "$SKIP_OPENSSL" -eq 0 ]; then
    section "OpenSSL"

    SSL_DIR="$EXT_DIR/ssl"
    SSL_LIB_DIR="$SSL_DIR/lib"

    if [ -f "$SSL_LIB_DIR/libssl.a" ] || [ -f "$SSL_LIB_DIR/ssl.lib" ] || \
       [ -f "$SSL_LIB_DIR/libssl.so" ] || [ -f "$SSL_LIB_DIR/libssl.dylib" ]; then
        ok "OpenSSL already present in $SSL_LIB_DIR — skipping"
    elif command -v openssl &>/dev/null && [ "$PLATFORM" = "linux" ]; then
        # On Linux, prefer the system OpenSSL and just create symlinks / copy headers
        info "Using system OpenSSL ..."
        SYSSSL_INC=""
        for d in /usr/include/openssl /usr/local/include/openssl; do
            [ -d "$d" ] && SYSSSL_INC="$(dirname "$d")" && break
        done
        SYSSSL_LIB=""
        for d in /usr/lib /usr/lib/x86_64-linux-gnu /usr/local/lib /usr/lib64; do
            [ -f "$d/libssl.a" ] || [ -f "$d/libssl.so" ] && SYSSSL_LIB="$d" && break
        done

        if [ -n "$SYSSSL_INC" ] && [ -n "$SYSSSL_LIB" ]; then
            mkdir -p "$SSL_DIR/include" "$SSL_DIR/lib"
            # Symlink headers
            ln -sfn "$SYSSSL_INC/openssl" "$SSL_DIR/include/openssl" 2>/dev/null || \
                cp -r "$SYSSSL_INC/openssl" "$SSL_DIR/include/"
            # Copy / symlink libs
            for f in "$SYSSSL_LIB"/libssl.* "$SYSSSL_LIB"/libcrypto.*; do
                [ -e "$f" ] && ln -sf "$f" "$SSL_DIR/lib/" 2>/dev/null || cp "$f" "$SSL_DIR/lib/"
            done
            ok "System OpenSSL linked into $SSL_DIR"
        else
            warn "System OpenSSL not found; attempting to build from source ..."
            _build_openssl_from_source "$SSL_DIR"
        fi
    else
        info "Building OpenSSL from source (this may take a while) ..."
        clone_if_missing "OpenSSL" \
            "https://github.com/openssl/openssl.git" \
            "$EXT_DIR/openssl_src" \
            "openssl-3.3.0"

        mkdir -p "$SSL_DIR"
        cd "$EXT_DIR/openssl_src"
        if [[ "$PLATFORM" == windows* ]]; then
            perl Configure mingw64 --prefix="$SSL_DIR" --openssldir="$SSL_DIR/ssl" no-shared
        else
            ./config --prefix="$SSL_DIR" --openssldir="$SSL_DIR/ssl" no-shared
        fi
        make -j"$(nproc 2>/dev/null || sysctl -n hw.logicalcpu 2>/dev/null || echo 4)"
        make install_sw
        cd "$SCRIPT_DIR"
        ok "OpenSSL built and installed"
    fi
fi

# ===========================================================================
#  6. Print build instructions
# ===========================================================================
section "Setup Complete"

echo -e "${C_GREEN}All dependencies are ready.${C_RESET}"
echo ""
echo -e "${C_CYAN}To build the Editor:${C_RESET}"
echo "  mkdir -p build && cd build"
echo "  cmake .. -DSTUPA_BUILD_EDITOR=ON -DSTUPA_BUILD_GAME=OFF -DCMAKE_BUILD_TYPE=Release"
echo "  cmake --build . --config Release --parallel"
echo ""
echo -e "${C_CYAN}To build the Game:${C_RESET}"
echo "  mkdir -p build && cd build"
echo "  cmake .. -DSTUPA_BUILD_GAME=ON -DSTUPA_BUILD_EDITOR=OFF -DCMAKE_BUILD_TYPE=Release \\"
echo "            -DSTUPA_GAME_SCENE=\"../Scenes/game.json\""
echo "  cmake --build . --config Release --parallel"
echo ""
echo -e "${C_CYAN}To build both at once:${C_RESET}"
echo "  cmake .. -DSTUPA_BUILD_EDITOR=ON -DSTUPA_BUILD_GAME=ON -DCMAKE_BUILD_TYPE=Release"
echo ""
