#pragma once
#include <string>
#include <cstdlib>
#include <iostream>
#include <fstream>
#include <vector>
#include <cstdio>
#include <memory>

// this file is used by editor to build a standalone executable version of the game, which can be distributed and run without the editor. 
// it compiles the game code and all dependencies into a single executable, and can also launch the built executable after building. 
// absolutely not written by ai yeahhhhhhh ik im learning but its boring to write this kind of code and its not really game code its more like build system code so yeahhhhhh 
class GameBuilder {
public:
    static bool BuildGame(const std::string& scenePath, const std::string& outputName = "game", std::vector<std::string>* outMessages = nullptr) {
        if(outMessages) outMessages->clear();

        auto logMessage = [outMessages](const std::string& msg) {
            std::cout << msg << std::endl;
            if(outMessages) outMessages->push_back(msg);
        };

        logMessage("\n[BUILD] ========================================");
        logMessage("[BUILD] Building standalone game...");
        logMessage("[BUILD] Scene: " + scenePath);
        logMessage("[BUILD] Output: " + outputName + ".exe");
        logMessage("[BUILD] ========================================\n");

        std::string compiler = "full path to/llvm-mingw-20251216-ucrt-x86_64/bin/g++.exe";

        std::string cmd = compiler +
            " -g -std=c++17 -D_HAS_ASSIMP"
            " -I./include -I./include/gusmo -I./imgui -I./imgui/backends -I./entt/src -I./assimp/include"
            " -I./include/json/include -I./bullet3-3.25/src -I./ssl/include -I./scripts"
            " -L./lib -L./scripts -L./assimp/lib -L./bullet3-3.25/build3/lib -L./ssl/lib"
            " ./src/game_main.cpp ./src/renderer.cpp ./src/shaders.cpp ./src/camera.cpp"
            " ./src/imguiManager.cpp ./src/inputManager.cpp ./src/scenemanager.cpp"
            " ./src/resources.cpp ./src/modelloader.cpp ./src/sceneserializer.cpp"
            " ./src/bulletPhysics.cpp ./src/components.cpp ./src/logger.cpp ./src/guizmoManager.cpp ./src/glad.c"
            " ./src/DebugOverlay.cpp" 
            " ./include/gusmo/ImGuizmo.cpp"
            " ./imgui/imgui.cpp ./imgui/imgui_draw.cpp ./imgui/imgui_widgets.cpp"
            " ./imgui/imgui_tables.cpp ./imgui/backends/imgui_impl_glfw.cpp"
            " ./imgui/backends/imgui_impl_opengl3.cpp"
            " -lglfw3dll -lopengl32 -lgdi32 -lassimp -lLinearMath"
            " -lBullet3Common -lBulletCollision -lBulletDynamics -lssl -lcrypto"
            " -o ./" + outputName + ".exe 2>&1";

        // Capture output in real-time
        FILE* pipe = popen(cmd.c_str(), "r");
        if(!pipe) {
            logMessage("[BUILD] ✗ Failed to execute compiler!");
            return false;
        }

        char buffer[256];
        std::string fullOutput;
        while(fgets(buffer, sizeof(buffer), pipe) != nullptr) {
            std::string line(buffer);
            // Remove trailing newline
            if(!line.empty() && line.back() == '\n') line.pop_back();
            logMessage(line);
            fullOutput += line + "\n";
        }

        int exitCode = pclose(pipe);

        if(exitCode == 0) {
            logMessage("\n[BUILD] ✓ BUILD SUCCESSFUL!");
            logMessage("[BUILD] Executable: " + outputName + ".exe");
            logMessage("[BUILD] Ready to distribute!");
            logMessage("[BUILD] ========================================\n");
            return true;
        } else {
            logMessage("\n[BUILD] ✗ BUILD FAILED!");
            logMessage("[BUILD] Check compiler output above");
            logMessage("[BUILD] ========================================\n");
            return false;
        }
    }

    static void LaunchGameExe(const std::string& exeName = "game", const std::string& scenePath = "") {
        std::string cmd = "./" + exeName + ".exe";
        if(!scenePath.empty()) {
            cmd += " \"" + scenePath + "\"";
        }

        #ifdef _WIN32
        cmd = "start " + cmd;
        #endif

        std::cout << "[LAUNCH] Starting: " << exeName << ".exe" << std::endl;
        std::system(cmd.c_str());
    }
};