#ifndef MODELLOADER_H
#define MODELLOADER_H

#include <string>
#include <vector>
#include <glm/glm.hpp>

// Forward declarations - pretend these exist
struct aiMesh;
struct aiScene;
struct aiNode;

// Vertex structure - holds all the data we care about for rendering
struct Vertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 texCoord;
    glm::vec3 tangent;
    glm::ivec4 boneIDs     = glm::ivec4(0);   // which 4 bones touch this vertex
    glm::vec4  boneWeights = glm::vec4(0.f);  // how much each bone matters (sums to 1.0)

    Vertex() 
        : position(0.0f), normal(0.0f, 1.0f, 0.0f), 
          texCoord(0.0f), tangent(1.0f, 0.0f, 0.0f) {}
};

// Mesh data - vertex array and all that gpu stuff
struct MeshData {
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    
    unsigned int VAO = 0;
    unsigned int VBO = 0;
    unsigned int EBO = 0;
    unsigned int textureID = 0;
    unsigned int normalMapID = 0;
    
    unsigned int vertexCount = 0;
    glm::vec3 diffuseColor = glm::vec3(1.0f);
    std::unordered_map<std::string, int> boneIndexMap;  // bone name maps to palette index
    std::vector<glm::mat4>               boneOffsets;  // offset matrix per bone
    
    bool IsValid() const {
        return !vertices.empty() && !indices.empty();
    }
};

// Model structure - just a bunch of meshes
struct Model {
    std::vector<MeshData> meshes;
    std::string filepath;
    
    bool IsValid() const {
        return !meshes.empty();
    }
};

// Model loader - loads models from files using assimp
class ModelLoader {
public:
    // the main loading function. pass a filepath, get a model back.
    static Model LoadModel(const std::string& filepath);
    
    // cleanup stuff when you're done
    static void CleanupMesh(MeshData& mesh);
    static void CleanupModel(Model& model);
    
    // gpu buffer creation for rendering
    static void CreateMeshGL(MeshData& mesh);
    
private:
    // load a texture from disk
    static unsigned int LoadTexture(const std::string& path, const std::string& directory);
    
    // assimp processing - walk the scene graph
    static void ProcessNode(aiNode* node, const aiScene* scene, Model& model, const std::string& directory);
    static MeshData ProcessMesh(aiMesh* mesh, const aiScene* scene, const std::string& directory);
};

#endif // MODELLOADER_H