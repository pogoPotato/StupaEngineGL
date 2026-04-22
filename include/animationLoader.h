#pragma once

#include <string>
#include <vector>
#include <glm/glm.hpp>
#include <entt/entt.hpp>

// forward declarations - for people who don't trust the compiler
struct aiScene;
struct aiAnimation;
struct aiNode;
struct aiMesh;

// AnimationLoader - loads animations from various cursed formats
class AnimationLoader {
public:
    // this loads animation from fbx and other nonsense formats 
    static std::vector<class Animation> LoadAnimationsFromFile(const std::string& filepath);
    
    // extracts bones and their hierarchy from the mesh data 
    static void CreateBoneHierarchy(
        entt::registry& registry,
        entt::entity parentEntity,
        aiNode* node,
        const glm::mat4& parentTransform
    );
    
    // grabs bone weights and data. where the real magic happens i guess
    static void ExtractBoneData(
        aiMesh* mesh,
        std::vector<class BoneWeights>& outWeights
    );
    
private:
    static void ProcessAnimationNode(
        aiNode* node,
        const aiAnimation* animation,
        std::vector<class AnimationTrack>& tracks,
        const glm::mat4& parentTransform
    );
};

// BoneWeights - stores bone influence data per vertex
struct BoneWeights {
    std::vector<int> boneIndices;
    std::vector<float> weights;
};
