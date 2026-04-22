# =============================================================================
#  STUPA Engine - Dependency Setup Script (Windows PowerShell)
#  Clones and builds all external libraries into the External/ folder.
#
#  Usage:
#    .\setup_deps.ps1
#    .\setup_deps.ps1 -SkipBullet -SkipAssimp
#    .\setup_deps.ps1 -Help
# =============================================================================

param(
    [switch]$SkipBullet,
    [switch]$SkipAssimp,
    [switch]$SkipGlfw,
    [switch]$SkipOpenSSL,
    [switch]$Help
)

# ---------------------------------------------------------------------------
# Help
# ---------------------------------------------------------------------------
if ($Help) {
    Write-Host @"
Usage: .\setup_deps.ps1 [options]

Options:
  -SkipBullet   Skip Bullet3 physics library
  -SkipAssimp   Skip Assimp model loading library
  -SkipGlfw     Skip GLFW windowing library
  -SkipOpenSSL  Skip OpenSSL
  -Help         Show this message
"@
    exit 0
}

# ---------------------------------------------------------------------------
# Colour helpers
# ---------------------------------------------------------------------------
function Write-Section($msg) {
    Write-Host ""
    Write-Host "======================================" -ForegroundColor Cyan
    Write-Host "  $msg" -ForegroundColor Cyan
    Write-Host "======================================" -ForegroundColor Cyan
}
function Write-Info($msg)  { Write-Host "[INFO]  $msg" -ForegroundColor Cyan }
function Write-Ok($msg)    { Write-Host "[ OK ]  $msg" -ForegroundColor Green }
function Write-Warn($msg)  { Write-Host "[WARN]  $msg" -ForegroundColor Yellow }
function Write-Err($msg)   { Write-Host "[ERR ]  $msg" -ForegroundColor Red }

# ---------------------------------------------------------------------------
# Check prerequisites
# ---------------------------------------------------------------------------
function Require-Command($cmd, $hint) {
    if (-not (Get-Command $cmd -ErrorAction SilentlyContinue)) {
        Write-Err "Required tool not found: $cmd  →  $hint"
        exit 1
    }
}

Require-Command "git"   "Install Git from https://git-scm.com"
Require-Command "cmake" "Install CMake from https://cmake.org  (add to PATH)"

# ---------------------------------------------------------------------------
# Paths
# ---------------------------------------------------------------------------
$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$ExtDir    = Join-Path $ScriptDir "External"
$LibDir    = Join-Path $ScriptDir "lib"

New-Item -ItemType Directory -Force -Path $ExtDir | Out-Null
New-Item -ItemType Directory -Force -Path $LibDir  | Out-Null

Write-Info "External dir : $ExtDir"
Write-Info "Lib dir      : $LibDir"

# ---------------------------------------------------------------------------
# Helper: clone a repo if the destination does not already contain a .git dir
# ---------------------------------------------------------------------------
function Clone-IfMissing($Name, $Url, $Dest, $Branch = "") {
    if (Test-Path (Join-Path $Dest ".git")) {
        Write-Ok "$Name already cloned — skipping"
        return
    }
    Write-Info "Cloning $Name ..."
    $branchArgs = @()
    if ($Branch) { $branchArgs = @("--branch", $Branch) }
    git clone --depth 1 @branchArgs $Url $Dest
    if ($LASTEXITCODE -ne 0) { Write-Err "Failed to clone $Name"; exit 1 }
    Write-Ok "$Name cloned"
}

# ---------------------------------------------------------------------------
# Helper: run cmake configure + build + install
# ---------------------------------------------------------------------------
function CMake-Build($Name, $SrcDir, $BuildDir, $InstallDir, [string[]]$ExtraArgs) {
    Write-Info "Configuring $Name ..."
    New-Item -ItemType Directory -Force -Path $BuildDir | Out-Null

    $configArgs = @(
        "-S", $SrcDir,
        "-B", $BuildDir,
        "-DCMAKE_BUILD_TYPE=Release"
    )
    if ($InstallDir) {
        $configArgs += "-DCMAKE_INSTALL_PREFIX=$InstallDir"
    }
    $configArgs += $ExtraArgs

    cmake @configArgs
    if ($LASTEXITCODE -ne 0) { Write-Err "$Name configure failed"; exit 1 }

    $cores = (Get-CimInstance Win32_ComputerSystem).NumberOfLogicalProcessors
    cmake --build $BuildDir --config Release --parallel $cores
    if ($LASTEXITCODE -ne 0) { Write-Err "$Name build failed"; exit 1 }

    if ($InstallDir) {
        cmake --install $BuildDir --config Release
        if ($LASTEXITCODE -ne 0) { Write-Err "$Name install failed"; exit 1 }
    }

    Write-Ok "$Name built successfully"
}

# ===========================================================================
#  1. Header-only / source-only libraries
# ===========================================================================
Write-Section "Header-only / source-included libraries"

Clone-IfMissing "EnTT" `
    "https://github.com/skypjack/entt.git" `
    (Join-Path $ExtDir "entt")

Clone-IfMissing "nlohmann/json" `
    "https://github.com/nlohmann/json.git" `
    (Join-Path $ExtDir "json")

Clone-IfMissing "Dear ImGui" `
    "https://github.com/ocornut/imgui.git" `
    (Join-Path $ExtDir "imgui") `
    "docking"

Clone-IfMissing "ImGuizmo" `
    "https://github.com/CedricGuillemet/ImGuizmo.git" `
    (Join-Path $ExtDir "gusmo")

# ===========================================================================
#  2. GLFW
# ===========================================================================
if (-not $SkipGlfw) {
    Write-Section "GLFW"

    $GlfwDir = Join-Path $ExtDir "glfw"
    Clone-IfMissing "GLFW" `
        "https://github.com/glfw/glfw.git" `
        $GlfwDir `
        "3.4"

    $libExists = (Test-Path (Join-Path $LibDir "glfw3dll.lib")) -or `
                 (Test-Path (Join-Path $LibDir "libglfw3dll.a")) -or `
                 (Test-Path (Join-Path $LibDir "libglfw3.a"))

    if (-not $libExists) {
        CMake-Build "GLFW" $GlfwDir (Join-Path $GlfwDir "build") $null @(
            "-DGLFW_BUILD_EXAMPLES=OFF",
            "-DGLFW_BUILD_TESTS=OFF",
            "-DGLFW_BUILD_DOCS=OFF",
            "-DBUILD_SHARED_LIBS=ON"
        )

        # Copy output libs to lib/
        Get-ChildItem -Path (Join-Path $GlfwDir "build") -Recurse `
            -Include "*.dll","*.lib","*.a" |
            Copy-Item -Destination $LibDir -Force
        Write-Ok "GLFW libraries copied to $LibDir"
    } else {
        Write-Ok "GLFW library already in lib/ — skipping build"
    }
}

# ===========================================================================
#  3. Assimp
# ===========================================================================
if (-not $SkipAssimp) {
    Write-Section "Assimp"

    $AssimpDir    = Join-Path $ExtDir "assimp"
    $AssimpLibDir = Join-Path $AssimpDir "lib"

    Clone-IfMissing "Assimp" `
        "https://github.com/assimp/assimp.git" `
        $AssimpDir `
        "v5.4.3"

    $alreadyBuilt = (Test-Path $AssimpLibDir) -and `
                    (Get-ChildItem $AssimpLibDir -ErrorAction SilentlyContinue).Count -gt 0

    if (-not $alreadyBuilt) {
        CMake-Build "Assimp" $AssimpDir (Join-Path $AssimpDir "build") $AssimpDir @(
            "-DASSIMP_BUILD_TESTS=OFF",
            "-DASSIMP_BUILD_ASSIMP_TOOLS=OFF",
            "-DASSIMP_BUILD_SAMPLES=OFF",
            "-DLIBRARY_SUFFIX="
        )
    } else {
        Write-Ok "Assimp lib dir already populated — skipping build"
    }
}

# ===========================================================================
#  4. Bullet3
# ===========================================================================
if (-not $SkipBullet) {
    Write-Section "Bullet3 Physics"

    $BulletDir    = Join-Path $ExtDir "bullet3-3.25"
    $BulletLibDir = Join-Path $BulletDir "build3\lib"

    Clone-IfMissing "Bullet3" `
        "https://github.com/bulletphysics/bullet3.git" `
        $BulletDir `
        "3.25"

    $alreadyBuilt = (Test-Path $BulletLibDir) -and `
                    (Get-ChildItem $BulletLibDir -ErrorAction SilentlyContinue).Count -gt 0

    if (-not $alreadyBuilt) {
        CMake-Build "Bullet3" $BulletDir (Join-Path $BulletDir "build3") (Join-Path $BulletDir "build3") @(
            "-DBUILD_SHARED_LIBS=OFF",
            "-DBUILD_UNIT_TESTS=OFF",
            "-DBUILD_CPU_DEMOS=OFF",
            "-DBUILD_OPENGL3_DEMOS=OFF",
            "-DBUILD_BULLET2_DEMOS=OFF",
            "-DINSTALL_LIBS=ON"
        )
    } else {
        Write-Ok "Bullet3 lib dir already populated — skipping build"
    }
}

# ===========================================================================
#  5. OpenSSL  (pre-built via winget / vcpkg fallback)
# ===========================================================================
if (-not $SkipOpenSSL) {
    Write-Section "OpenSSL"

    $SslDir    = Join-Path $ExtDir "ssl"
    $SslLibDir = Join-Path $SslDir "lib"
    $SslIncDir = Join-Path $SslDir "include"

    $alreadyPresent = (Test-Path (Join-Path $SslLibDir "ssl.lib")) -or `
                      (Test-Path (Join-Path $SslLibDir "libssl.a"))

    if ($alreadyPresent) {
        Write-Ok "OpenSSL already present in $SslDir — skipping"
    } else {
        # ---- Try vcpkg first ------------------------------------------------
        $vcpkgExe = Get-Command "vcpkg" -ErrorAction SilentlyContinue
        if ($vcpkgExe) {
            Write-Info "Installing OpenSSL via vcpkg ..."
            vcpkg install openssl:x64-windows-static
            $vcpkgRoot = Split-Path (Split-Path $vcpkgExe.Source -Parent) -Parent
            $vcpkgInstalled = Join-Path $vcpkgRoot "installed\x64-windows-static"

            New-Item -ItemType Directory -Force -Path $SslLibDir | Out-Null
            New-Item -ItemType Directory -Force -Path $SslIncDir | Out-Null

            Copy-Item -Path (Join-Path $vcpkgInstalled "lib\ssl.lib")    -Destination $SslLibDir -Force -ErrorAction SilentlyContinue
            Copy-Item -Path (Join-Path $vcpkgInstalled "lib\crypto.lib") -Destination $SslLibDir -Force -ErrorAction SilentlyContinue
            Copy-Item -Path (Join-Path $vcpkgInstalled "lib\libssl.a")   -Destination $SslLibDir -Force -ErrorAction SilentlyContinue
            Copy-Item -Path (Join-Path $vcpkgInstalled "lib\libcrypto.a")-Destination $SslLibDir -Force -ErrorAction SilentlyContinue
            Copy-Item -Recurse -Path (Join-Path $vcpkgInstalled "include\openssl") -Destination $SslIncDir -Force -ErrorAction SilentlyContinue

            Write-Ok "OpenSSL installed via vcpkg"
        } else {
            # ---- Try winget openssl -----------------------------------------
            $wingetExe = Get-Command "winget" -ErrorAction SilentlyContinue
            if ($wingetExe) {
                Write-Info "Installing OpenSSL via winget ..."
                winget install --id ShiningLight.OpenSSL.Light -e --accept-source-agreements --accept-package-agreements
                # Default install path
                $sysOpenSSL = "C:\Program Files\OpenSSL-Win64"
                if (Test-Path $sysOpenSSL) {
                    New-Item -ItemType Directory -Force -Path $SslLibDir | Out-Null
                    New-Item -ItemType Directory -Force -Path $SslIncDir | Out-Null
                    Copy-Item -Recurse -Path (Join-Path $sysOpenSSL "lib\*")     -Destination $SslLibDir -Force
                    Copy-Item -Recurse -Path (Join-Path $sysOpenSSL "include\*") -Destination $SslIncDir -Force
                    Write-Ok "OpenSSL copied from winget install"
                } else {
                    Write-Warn "winget installed OpenSSL but expected path not found: $sysOpenSSL"
                    Write-Warn "Manually copy OpenSSL lib/ and include/ into $SslDir"
                }
            } else {
                Write-Warn "Neither vcpkg nor winget found."
                Write-Warn "Please install OpenSSL manually and copy into:"
                Write-Warn "  $SslLibDir   (ssl.lib / libssl.a + crypto.lib / libcrypto.a)"
                Write-Warn "  $SslIncDir   (openssl/ header folder)"
            }
        }
    }
}

# ===========================================================================
#  Done — print build instructions
# ===========================================================================
Write-Section "Setup Complete"

Write-Host ""
Write-Host "All dependencies are ready." -ForegroundColor Green
Write-Host ""
Write-Host "To build the Editor:" -ForegroundColor Cyan
Write-Host '  mkdir build; cd build'
Write-Host '  cmake .. -DSTUPA_BUILD_EDITOR=ON -DSTUPA_BUILD_GAME=OFF -DCMAKE_BUILD_TYPE=Release'
Write-Host '  cmake --build . --config Release --parallel'
Write-Host ""
Write-Host "To build the Game:" -ForegroundColor Cyan
Write-Host '  mkdir build; cd build'
Write-Host '  cmake .. -DSTUPA_BUILD_GAME=ON -DSTUPA_BUILD_EDITOR=OFF -DCMAKE_BUILD_TYPE=Release -DSTUPA_GAME_SCENE="..\Scenes\game.json"'
Write-Host '  cmake --build . --config Release --parallel'
Write-Host ""
Write-Host "To build both:" -ForegroundColor Cyan
Write-Host '  cmake .. -DSTUPA_BUILD_EDITOR=ON -DSTUPA_BUILD_GAME=ON -DCMAKE_BUILD_TYPE=Release'
Write-Host ""
