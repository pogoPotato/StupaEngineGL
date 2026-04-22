#pragma once
#include <string>
#include <unordered_map>
#include <functional>
#include <memory>
#include <vector>
#include <fstream>
#include "ScriptBase.h"

class ScriptManager {
private:
    using ScriptCreator = std::function<std::unique_ptr<ScriptBase>()>;
    std::unordered_map<std::string, ScriptCreator> scriptRegistry;
    
public:
    static ScriptManager& Instance() {
        static ScriptManager instance;
        return instance;
    }
    
    template<typename T>
    void RegisterScript(const std::string& name) {
        scriptRegistry[name] = []() -> std::unique_ptr<ScriptBase> {
            return std::make_unique<T>();
        };
    }
    
    std::unique_ptr<ScriptBase> CreateScript(const std::string& name) {
        auto it = scriptRegistry.find(name);
        if (it != scriptRegistry.end()) {
            return it->second();
        }
        return nullptr;
    }
    
    std::vector<std::string> GetAllScriptNames() {
        std::vector<std::string> names;
        for (const auto& [name, _] : scriptRegistry) {
            names.push_back(name);
        }
        return names;
    }
    
    // Create new script file
    bool CreateScriptFile(const std::string& scriptName) {
        std::string headerPath = "scripts/" + scriptName + ".h";
        
        std::ofstream file(headerPath);
        if (!file.is_open()) return false;
        
        file << "#pragma once\n";
        file << "#include \"StupaEngine.h\"\n";
        file << "class " << scriptName << " : public ScriptBase {\n";
        file << "public:\n";
        file << "    void OnCreate() override {\n";
        file << "        // Initialize your script here\n";
        file << "    }\n\n";
        file << "    void OnUpdate(float deltaTime) override {\n";
        file << "        // Update logic here\n";
        file << "    }\n\n";
        file << "    void OnCollisionEnter(entt::entity other) override {\n";
        file << "        // Handle collision\n";
        file << "    }\n";
        file << "};\n";
        file.close();
        return true;
    }
};