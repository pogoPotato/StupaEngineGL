#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <fstream>
#include <sstream>
#include <iostream>

// Simple JSON-like manifest parser (no external JSON lib needed) also a cooked asset thing majority unused was trying to make big things
// while learnign didnt work
//out how i intended it to work
class ManifestLoader {
public:
    struct AssetInfo {
        std::string filename;
        std::string cookedName;
        std::string type;          // "fbx", "obj", "texture", etc.
        std::string originalHash;
        int originalSize;
        int cookedSize;
        float compressionRatio;
        bool encrypted;
        std::string cookedPath;
    };

    struct Manifest {
        int version;
        bool encrypted;
        int assetCount;
        std::string timestamp;
        std::unordered_map<std::string, AssetInfo> assets;
    };

    // Load manifest.json from Stupa cooker output
    static Manifest LoadManifest(const std::string& manifestPath) {
        Manifest manifest;
        manifest.version = 0;
        manifest.encrypted = false;
        manifest.assetCount = 0;

        std::ifstream file(manifestPath);
        if(!file.is_open()) {
            std::cerr << "[ERROR] Cannot open manifest: " << manifestPath << std::endl;
            return manifest;
        }

        std::stringstream buffer;
        buffer << file.rdbuf();
        std::string content = buffer.str();
        file.close();

        // Parse JSON manually (simple parser for this specific format)
        try {
            // Extract version
            size_t versionPos = content.find("\"version\":");
            if(versionPos != std::string::npos) {
                sscanf(content.c_str() + versionPos, "\"version\": %d", &manifest.version);
            }

            // Extract encrypted
            size_t encPos = content.find("\"encrypted\":");
            if(encPos != std::string::npos) {
                std::string encStr = content.substr(encPos + 12, 5);
                manifest.encrypted = (encStr.find("true") != std::string::npos);
            }

            // Extract asset_count
            size_t countPos = content.find("\"asset_count\":");
            if(countPos != std::string::npos) {
                sscanf(content.c_str() + countPos, "\"asset_count\": %d", &manifest.assetCount);
            }

            // Extract timestamp
            size_t tsPos = content.find("\"timestamp\":");
            if(tsPos != std::string::npos) {
                size_t start = content.find("\"", tsPos + 12) + 1;
                size_t end = content.find("\"", start);
                if(start < content.length() && end < content.length()) {
                    manifest.timestamp = content.substr(start, end - start);
                }
            }

            // Extract assets
            size_t assetsPos = content.find("\"assets\":");
            if(assetsPos != std::string::npos) {
                size_t assetsStart = content.find("{", assetsPos);
                size_t assetsEnd = content.rfind("}");
                
                if(assetsStart != std::string::npos && assetsEnd != std::string::npos) {
                    std::string assetsStr = content.substr(assetsStart, assetsEnd - assetsStart + 1);
                    ParseAssets(assetsStr, manifest.assets);
                }
            }

            std::cout << " Manifest loaded: " << manifestPath << std::endl;
            std::cout << "  Version: " << manifest.version << std::endl;
            std::cout << "  Encrypted: " << (manifest.encrypted ? "Yes" : "No") << std::endl;
            std::cout << "  Assets: " << manifest.assetCount << std::endl;

            return manifest;

        } catch(...) {
            std::cerr << "[ERROR] Failed to parse manifest" << std::endl;
            return manifest;
        }
    }

    // Get asset info by filename
    static AssetInfo* GetAsset(Manifest& manifest, const std::string& filename) {
        auto it = manifest.assets.find(filename);
        if(it != manifest.assets.end()) {
            return &it->second;
        }
        return nullptr;
    }

    // Print manifest info
    static void PrintManifest(const Manifest& manifest) {
        std::cout << "Version: " << manifest.version << std::endl;
        std::cout << "Encrypted: " << (manifest.encrypted ? "Yes" : "No") << std::endl;
        std::cout << "Timestamp: " << manifest.timestamp << std::endl;
        std::cout << "Assets: " << manifest.assetCount << std::endl;
        std::cout << "\nAsset List:" << std::endl;

        for(const auto& [name, info] : manifest.assets) {
            std::cout << "  " << name << std::endl;
            std::cout << "    Cooked: " << info.cookedName << std::endl;
            std::cout << "    Type: " << info.type << std::endl;
            std::cout << "    Original: " << info.originalSize << " bytes" << std::endl;
            std::cout << "    Cooked: " << info.cookedSize << " bytes" << std::endl;
            std::cout << "    Ratio: " << info.compressionRatio << "x" << std::endl;
            std::cout << "    Hash: " << info.originalHash << std::endl;
        }
    }

private:
    static void ParseAssets(const std::string& assetsStr, 
                           std::unordered_map<std::string, AssetInfo>& assets) {
        // Simple parser for assets object
        // Looks for patterns like "filename.fbx": { ... }
        
        size_t pos = 0;
        while(pos < assetsStr.length()) {
            // Find next asset key
            size_t keyStart = assetsStr.find("\"", pos);
            if(keyStart == std::string::npos) break;
            
            size_t keyEnd = assetsStr.find("\"", keyStart + 1);
            if(keyEnd == std::string::npos) break;
            
            std::string key = assetsStr.substr(keyStart + 1, keyEnd - keyStart - 1);
            
            // Skip if it's not a filename (has extension)
            if(key.find(".") == std::string::npos) {
                pos = keyEnd + 1;
                continue;
            }

            // Find the object for this asset
            size_t objStart = assetsStr.find("{", keyEnd);
            size_t objEnd = FindMatchingBrace(assetsStr, objStart);
            
            if(objStart == std::string::npos || objEnd == std::string::npos) {
                pos = keyEnd + 1;
                continue;
            }

            std::string objStr = assetsStr.substr(objStart, objEnd - objStart + 1);
            AssetInfo info;
            info.filename = key;
            ParseAssetObject(objStr, info);
            assets[key] = info;

            pos = objEnd + 1;
        }
    }

    static void ParseAssetObject(const std::string& objStr, AssetInfo& info) {
        // Extract fields from asset object
        ExtractString(objStr, "\"cooked_name\":", info.cookedName);
        ExtractString(objStr, "\"type\":", info.type);
        ExtractString(objStr, "\"original_hash\":", info.originalHash);
        ExtractInt(objStr, "\"original_size\":", info.originalSize);
        ExtractInt(objStr, "\"cooked_size\":", info.cookedSize);
        ExtractFloat(objStr, "\"compression_ratio\":", info.compressionRatio);
        ExtractBool(objStr, "\"encrypted\":", info.encrypted);
        ExtractString(objStr, "\"cooked_path\":", info.cookedPath);
    }

    static void ExtractString(const std::string& str, const std::string& key, std::string& value) {
        size_t pos = str.find(key);
        if(pos == std::string::npos) return;
        
        size_t start = str.find("\"", pos + key.length());
        if(start == std::string::npos) return;
        
        size_t end = str.find("\"", start + 1);
        if(end == std::string::npos) return;
        
        value = str.substr(start + 1, end - start - 1);
    }

    static void ExtractInt(const std::string& str, const std::string& key, int& value) {
        size_t pos = str.find(key);
        if(pos != std::string::npos) {
            sscanf(str.c_str() + pos + key.length(), "%d", &value);
        }
    }

    static void ExtractFloat(const std::string& str, const std::string& key, float& value) {
        size_t pos = str.find(key);
        if(pos != std::string::npos) {
            sscanf(str.c_str() + pos + key.length(), "%f", &value);
        }
    }

    static void ExtractBool(const std::string& str, const std::string& key, bool& value) {
        size_t pos = str.find(key);
        if(pos != std::string::npos) {
            std::string substr = str.substr(pos + key.length(), 10);
            value = (substr.find("true") != std::string::npos);
        }
    }

    static size_t FindMatchingBrace(const std::string& str, size_t openPos) {
        int depth = 1;
        for(size_t i = openPos + 1; i < str.length(); ++i) {
            if(str[i] == '{') depth++;
            else if(str[i] == '}') depth--;
            if(depth == 0) return i;
        }
        return std::string::npos;
    }
};