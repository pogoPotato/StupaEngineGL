// AnimationLoader.cpp
// loads animations from fbx and other nonsense formats using assimp, and converts them to our --update it doesnt
#include "animationLoader.h"
#include "components.h"
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <algorithm>
#include <iostream>

// ─── Internal helpers ─────────────────────────────────────────────────────────

// Find the lower-bracket index for a time `t` in a key array.
// Returns the index of the last key whose time (in seconds) <= t.
template<typename TKey>
static unsigned int FindLoBracket(const TKey* keys, unsigned int count, float t, double tps)
{
    unsigned int lo = 0;
    for (unsigned int i = 0; i + 1 < count; i++)
    {
        if ((float)(keys[i].mTime / tps) <= t)
            lo = i;
        else
            break;
    }
    return lo;
}

// Sample a position array at time t (seconds), returning interpolated vec3.
static glm::vec3 SamplePosition(const aiVectorKey* keys, unsigned int count, float t, double tps)
{
    if (count == 0) return glm::vec3(0.f);
    if (count == 1) return glm::vec3(keys[0].mValue.x, keys[0].mValue.y, keys[0].mValue.z);

    unsigned int lo = FindLoBracket(keys, count, t, tps);
    unsigned int hi = std::min(lo + 1, count - 1);
    if (lo == hi) return glm::vec3(keys[lo].mValue.x, keys[lo].mValue.y, keys[lo].mValue.z);

    float tLo = (float)(keys[lo].mTime / tps);
    float tHi = (float)(keys[hi].mTime / tps);
    float span = tHi - tLo;
    float a    = (span > 0.0001f) ? glm::clamp((t - tLo) / span, 0.f, 1.f) : 0.f;
    return glm::mix(
        glm::vec3(keys[lo].mValue.x, keys[lo].mValue.y, keys[lo].mValue.z),
        glm::vec3(keys[hi].mValue.x, keys[hi].mValue.y, keys[hi].mValue.z),
        a);
}

// Sample a rotation array at time t (seconds), returning slerped quat.
static glm::quat SampleRotation(const aiQuatKey* keys, unsigned int count, float t, double tps)
{
    if (count == 0) return glm::quat(1.f, 0.f, 0.f, 0.f);
    if (count == 1) return glm::quat(keys[0].mValue.w, keys[0].mValue.x, keys[0].mValue.y, keys[0].mValue.z);

    unsigned int lo = FindLoBracket(keys, count, t, tps);
    unsigned int hi = std::min(lo + 1, count - 1);
    if (lo == hi) return glm::quat(keys[lo].mValue.w, keys[lo].mValue.x, keys[lo].mValue.y, keys[lo].mValue.z);

    float tLo = (float)(keys[lo].mTime / tps);
    float tHi = (float)(keys[hi].mTime / tps);
    float span = tHi - tLo;
    float a    = (span > 0.0001f) ? glm::clamp((t - tLo) / span, 0.f, 1.f) : 0.f;
    return glm::slerp(
        glm::quat(keys[lo].mValue.w, keys[lo].mValue.x, keys[lo].mValue.y, keys[lo].mValue.z),
        glm::quat(keys[hi].mValue.w, keys[hi].mValue.x, keys[hi].mValue.y, keys[hi].mValue.z),
        a);
}

//load ainmations from fbx and other nonsense formats using assimp, and converts them to our format. this is a bit of a mess because
// of how assimp gives you animation data, but it works. also it does some weird sampling to get a unified keyframe set for each track.
std::vector<Animation> AnimationLoader::LoadAnimationsFromFile(const std::string& filepath)
{
    std::vector<Animation> animations;

    Assimp::Importer importer;
    const aiScene* scene = importer.ReadFile(
        filepath,
        aiProcess_Triangulate |
        aiProcess_FlipUVs     |
        aiProcess_CalcTangentSpace);

    if (!scene)
    {
        std::cerr << "[ERROR] Failed to load animations from: " << filepath << std::endl;
        return animations;
    }

    for (unsigned int i = 0; i < scene->mNumAnimations; i++)
    {
        const aiAnimation* aiAnim = scene->mAnimations[i];

        // FIX 1: Convert ticks to seconds
        double tps = (aiAnim->mTicksPerSecond > 0.0) ? aiAnim->mTicksPerSecond : 30.0;

        Animation anim;
        anim.name     = aiAnim->mName.C_Str();
        anim.duration = (float)(aiAnim->mDuration / tps);  // FIX 1: was mDuration (ticks)

        for (unsigned int j = 0; j < aiAnim->mNumChannels; j++)
        {
            const aiNodeAnim* aiChannel = aiAnim->mChannels[j];
            AnimationTrack track;
            track.boneName = aiChannel->mNodeName.C_Str();

            // Build unified time set in SECONDS (FIX 2)
            std::vector<float> times;
            times.reserve(aiChannel->mNumPositionKeys +
                          aiChannel->mNumRotationKeys +
                          aiChannel->mNumScalingKeys);

            for (unsigned int k = 0; k < aiChannel->mNumPositionKeys; k++)
                times.push_back((float)(aiChannel->mPositionKeys[k].mTime / tps));
            for (unsigned int k = 0; k < aiChannel->mNumRotationKeys; k++)
                times.push_back((float)(aiChannel->mRotationKeys[k].mTime / tps));
            for (unsigned int k = 0; k < aiChannel->mNumScalingKeys; k++)
                times.push_back((float)(aiChannel->mScalingKeys[k].mTime / tps));

            std::sort(times.begin(), times.end());
            times.erase(std::unique(times.begin(), times.end()), times.end());

            // FIX 3: Sample all channels at every unified time (not just matching times)
            for (float t : times)
            {
                AnimationKeyframe keyframe;
                keyframe.time     = t;  // FIX 2: already in seconds
                keyframe.position = SamplePosition(
                    aiChannel->mPositionKeys, aiChannel->mNumPositionKeys, t, tps);
                keyframe.rotation = SampleRotation(
                    aiChannel->mRotationKeys, aiChannel->mNumRotationKeys, t, tps);
                keyframe.scale    = SamplePosition(  // scale reuses the vec3 sampler
                    aiChannel->mScalingKeys,  aiChannel->mNumScalingKeys,  t, tps);

                track.keyframes.push_back(keyframe);
            }

            anim.tracks.push_back(std::move(track));
        }

        animations.push_back(std::move(anim));
    }

    std::cout << "[INFO] Loaded " << animations.size()
              << " animation(s) from: " << filepath << std::endl;
    return animations;
}

//hiarchy creation
void AnimationLoader::CreateBoneHierarchy(
    entt::registry& registry,
    entt::entity    parentEntity,
    aiNode*         node,
    const glm::mat4& parentTransform)
{
    if (!node) return;

    // aiMatrix4x4 is row-major; glm is column-major — transpose on load
    glm::mat4 nodeTransform(
        node->mTransformation.a1, node->mTransformation.b1,
        node->mTransformation.c1, node->mTransformation.d1,
        node->mTransformation.a2, node->mTransformation.b2,
        node->mTransformation.c2, node->mTransformation.d2,
        node->mTransformation.a3, node->mTransformation.b3,
        node->mTransformation.c3, node->mTransformation.d3,
        node->mTransformation.a4, node->mTransformation.b4,
        node->mTransformation.c4, node->mTransformation.d4);

    auto boneEntity = registry.create();

    Bone bone;
    bone.name   = node->mName.C_Str();
    bone.offset = nodeTransform;
    registry.emplace<Bone>(boneEntity, bone);

    Transform transform;
    transform.pos   = glm::vec3(nodeTransform[3]);
    transform.rot   = glm::quat_cast(glm::mat3(nodeTransform));
    transform.scale = glm::vec3(
        glm::length(glm::vec3(nodeTransform[0])),
        glm::length(glm::vec3(nodeTransform[1])),
        glm::length(glm::vec3(nodeTransform[2])));
    registry.emplace<Transform>(boneEntity, transform);

    if (parentEntity != entt::null)
    {
        registry.emplace<Parent>(boneEntity, parentEntity);
        if (!registry.all_of<Children>(parentEntity))
            registry.emplace<Children>(parentEntity);
        registry.get<Children>(parentEntity).list.push_back(boneEntity);
    }

    glm::mat4 globalTransform = parentTransform * nodeTransform;
    for (unsigned int i = 0; i < node->mNumChildren; i++)
        CreateBoneHierarchy(registry, boneEntity, node->mChildren[i], globalTransform);
}
//extract bone weights and data. where the real magic happens i guess
void AnimationLoader::ExtractBoneData(aiMesh* mesh, std::vector<BoneWeights>& outWeights)
{
    if (!mesh) return;
    outWeights.resize(mesh->mNumVertices);

    for (unsigned int i = 0; i < mesh->mNumBones; i++)
    {
        aiBone* bone = mesh->mBones[i];
        for (unsigned int j = 0; j < bone->mNumWeights; j++)
        {
            unsigned int vertexID = bone->mWeights[j].mVertexId;
            float        weight   = bone->mWeights[j].mWeight;
            if (vertexID < outWeights.size())
            {
                outWeights[vertexID].boneIndices.push_back(i);
                outWeights[vertexID].weights.push_back(weight);
            }
        }
    }
}