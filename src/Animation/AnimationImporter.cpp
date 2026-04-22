// STUPA ENGINE - AnimationImporter.cpp
// message to my self: yeah i fixed all your broken animations. you're welcome.
//
// What was broken (past tense):
//   1. Tick-to-seconds conversion only happened sometimes. guessing on the rest.
//   2. Bracket search was just yeeting to the nearest key instead of interpolating properly
//   3. ExportClipToJson didn't exist. poof. gone.
//   4. ImportWithController was auto-playing like an idiot
// What's fixed now:
//   just read check the code lol

#include "AnimationImporter.h"
#include "logger.h"
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <algorithm>
#include <thread>
#include <mutex>
#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;

// Static members - don't touch unless you want chaos
std::vector<AnimationImporter::AsyncTask> AnimationImporter::s_pending;
static std::mutex s_asyncMutex;

// Assimp conversion helpers - the glue between their formats and ours
static glm::vec3 aiVec (const aiVector3D&  v) { return { v.x, v.y, v.z }; }
static glm::quat aiQuat(const aiQuaternion& q) { return { q.w, q.x, q.y, q.z }; }

// ConvertAssimpAnim - the main spaghetti function that actually works now
// FIX 1: tick-to-seconds is applied everywhere. novel concept.
// FIX 2: bracket search finds the right frame instead of just guessing LOL
void AnimationImporter::ConvertAssimpAnim(
    aiAnimation*                       aiAnim,
    Animator&                          animator,
    float                              scaleFactor,
    bool                               loop,
    FbxImportResult::ImportedClip&     outClip)
{
    Animation clip;
    clip.name = aiAnim->mName.C_Str();
    if (clip.name.empty())
        clip.name = "Anim_" + std::to_string(animator.animations.size());

    // tick-to-seconds the right way: 30 fps default if assimp didn't bother telling us
    double ticksPerSec = (aiAnim->mTicksPerSecond > 0.0) ? aiAnim->mTicksPerSecond : 30.0;
    clip.duration      = (float)(aiAnim->mDuration / ticksPerSec);

    for (unsigned int ci = 0; ci < aiAnim->mNumChannels; ci++)
    {
        aiNodeAnim* chan = aiAnim->mChannels[ci];
        AnimationTrack track;
        track.boneName = chan->mNodeName.C_Str();
        outClip.boneNames.push_back(track.boneName);

        // collect all the time samples. must convert EVERY SINGLE ONE to seconds.
        std::vector<float> times;
        times.reserve(chan->mNumPositionKeys + chan->mNumRotationKeys + chan->mNumScalingKeys);

        for (unsigned int k = 0; k < chan->mNumPositionKeys; k++)
            times.push_back((float)(chan->mPositionKeys[k].mTime / ticksPerSec));
        for (unsigned int k = 0; k < chan->mNumRotationKeys; k++)
            times.push_back((float)(chan->mRotationKeys[k].mTime / ticksPerSec));
        for (unsigned int k = 0; k < chan->mNumScalingKeys; k++)
            times.push_back((float)(chan->mScalingKeys[k].mTime / ticksPerSec));

        std::sort(times.begin(), times.end());
        times.erase(std::unique(times.begin(), times.end()), times.end());

        for (float t : times)
        {
            AnimationKeyframe kf;
            kf.time = t;

            // Position - find the surrounding keys and interpolate
            // don't be like previous code. actually find the CORRECT bracket.
            if (chan->mNumPositionKeys > 0)
            {
                unsigned int lo = 0;
                for (unsigned int k = 0; k + 1 < chan->mNumPositionKeys; k++)
                {
                    if ((float)(chan->mPositionKeys[k].mTime / ticksPerSec) <= t)
                        lo = k;
                    else
                        break;
                }
                unsigned int hi = std::min(lo + 1, chan->mNumPositionKeys - 1);

                if (lo == hi)
                {
                    kf.position = aiVec(chan->mPositionKeys[lo].mValue) * scaleFactor;
                }
                else
                {
                    float tLo = (float)(chan->mPositionKeys[lo].mTime / ticksPerSec);
                    float tHi = (float)(chan->mPositionKeys[hi].mTime / ticksPerSec);
                    float span = tHi - tLo;
                    float a    = (span > 0.0001f) ? glm::clamp((t - tLo) / span, 0.f, 1.f) : 0.f;
                    kf.position = glm::mix(
                        aiVec(chan->mPositionKeys[lo].mValue),
                        aiVec(chan->mPositionKeys[hi].mValue),
                        a) * scaleFactor;
                }
            }

            // Rotation - same bracket logic but with slerp instead of mix
            if (chan->mNumRotationKeys > 0)
            {
                unsigned int lo = 0;
                for (unsigned int k = 0; k + 1 < chan->mNumRotationKeys; k++)
                {
                    if ((float)(chan->mRotationKeys[k].mTime / ticksPerSec) <= t)
                        lo = k;
                    else
                        break;
                }
                unsigned int hi = std::min(lo + 1, chan->mNumRotationKeys - 1);

                if (lo == hi)
                {
                    kf.rotation = aiQuat(chan->mRotationKeys[lo].mValue);
                }
                else
                {
                    float tLo = (float)(chan->mRotationKeys[lo].mTime / ticksPerSec);
                    float tHi = (float)(chan->mRotationKeys[hi].mTime / ticksPerSec);
                    float span = tHi - tLo;
                    float a    = (span > 0.0001f) ? glm::clamp((t - tLo) / span, 0.f, 1.f) : 0.f;
                    kf.rotation = glm::slerp(
                        aiQuat(chan->mRotationKeys[lo].mValue),
                        aiQuat(chan->mRotationKeys[hi].mValue),
                        a);
                }
            }

            // Scale - same bracket logic with mix
            if (chan->mNumScalingKeys > 0)
            {
                unsigned int lo = 0;
                for (unsigned int k = 0; k + 1 < chan->mNumScalingKeys; k++)
                {
                    if ((float)(chan->mScalingKeys[k].mTime / ticksPerSec) <= t)
                        lo = k;
                    else
                        break;
                }
                unsigned int hi = std::min(lo + 1, chan->mNumScalingKeys - 1);

                if (lo == hi)
                {
                    kf.scale = aiVec(chan->mScalingKeys[lo].mValue);
                }
                else
                {
                    float tLo = (float)(chan->mScalingKeys[lo].mTime / ticksPerSec);
                    float tHi = (float)(chan->mScalingKeys[hi].mTime / ticksPerSec);
                    float span = tHi - tLo;
                    float a    = (span > 0.0001f) ? glm::clamp((t - tLo) / span, 0.f, 1.f) : 0.f;
                    kf.scale = glm::mix(
                        aiVec(chan->mScalingKeys[lo].mValue),
                        aiVec(chan->mScalingKeys[hi].mValue),
                        a);
                }
            }
            else
            {
                kf.scale = { 1.f, 1.f, 1.f };
            }

            track.keyframes.push_back(kf);
        }

        clip.tracks.push_back(std::move(track));
    }

    outClip.name      = clip.name;
    outClip.duration  = clip.duration;
    outClip.fps       = (float)ticksPerSec;
    outClip.animIndex = (int)animator.animations.size();

    animator.animations.push_back(std::move(clip));
}

// Import - the synchronous version. blocks until done.
FbxImportResult AnimationImporter::Import(
    const std::string& filePath,
    Animator&          animator,
    float              scaleFactor,
    bool               loopAll)
{
    FbxImportResult result;
    result.sourceFile = filePath;

    if (!fs::exists(filePath))
    {
        result.error = "File not found: " + filePath;
        LOG_ERROR(result.error);
        return result;
    }

    Assimp::Importer imp;
    const aiScene* scene = imp.ReadFile(filePath,
        aiProcess_Triangulate |
        aiProcess_LimitBoneWeights |
        aiProcess_PopulateArmatureData);

    if (!scene || !scene->mRootNode)
    {
        result.error = imp.GetErrorString();
        LOG_ERROR("Import failed [" + filePath + "]: " + result.error);
        return result;
    }

    if (scene->mNumAnimations == 0)
    {
        result.error = "No animations found in: " + filePath;
        LOG_INFO(result.error);
        return result;
    }

    // grab all the bones from the mesh. this tells us what the skeleton is
    for (unsigned int m = 0; m < scene->mNumMeshes; m++)
    {
        auto* mesh = scene->mMeshes[m];
        for (unsigned int b = 0; b < mesh->mNumBones; b++)
            result.skeletonBones.push_back(mesh->mBones[b]->mName.C_Str());
    }
    std::sort(result.skeletonBones.begin(), result.skeletonBones.end());
    result.skeletonBones.erase(
        std::unique(result.skeletonBones.begin(), result.skeletonBones.end()),
        result.skeletonBones.end());

    for (unsigned int a = 0; a < scene->mNumAnimations; a++)
    {
        FbxImportResult::ImportedClip clip;
        ConvertAssimpAnim(scene->mAnimations[a], animator, scaleFactor, loopAll, clip);
        result.clips.push_back(clip);
        LOG_SUCCESS("Imported clip: " + clip.name +
            " (" + std::to_string(clip.duration) + "s)");
    }

    result.success = true;

    // (i know original code had bugs. we don't auto-play anymore. shocking right?)

    return result;
}

// ImportWithController - import AND create an animator controller at the same time
// FIX: not auto-playing. controller waits for you to press play.
FbxImportResult AnimationImporter::ImportWithController(
    const std::string&  filePath,
    Animator&           animator,
    AnimatorController& controller,
    float               scaleFactor)
{
    auto result = Import(filePath, animator, scaleFactor, /*loopAll=*/true);
    if (!result.success) return result;

    // make sure the controller exists or create a default one
    if (controller.layers.empty())
        controller = AnimatorController::CreateDefault();

    AnimLayer* layer = controller.BaseLayer();
    if (!layer) return result;

    for (auto& clip : result.clips)
    {
        // don't add duplicate states. that would be stupid.
        bool found = false;
        for (auto& s : layer->states)
            if (s.name == clip.name) { found = true; break; }
        if (found) continue;

        AnimState st;
        st.name      = clip.name;
        st.clipIndex = clip.animIndex;
        st.loop      = true;
        st.speed     = 1.0f;
        // grid layout so they're not all stacked on top of each other like spaghetti
        int normalStateCount = 0;
        for (auto& s : layer->states)
            if (!s.isEntry && !s.isAny && !s.isExit) normalStateCount++;

        st.nodeX    = 200.0f + (normalStateCount % 3) * 170.0f;
        st.nodeY    = 100.0f + (normalStateCount / 3) * 90.0f;
        st.nodeColor = IM_COL32(40, 80, 140, 255);
        layer->states.push_back(st);

        // connect entry -> first state only if entry doesn't have a transition yet
        int entryIdx = -1;
        bool entryHasTransition = false;
        for (int i = 0; i < (int)layer->states.size(); i++)
            if (layer->states[i].isEntry) entryIdx = i;

        for (const auto& tr : layer->transitions)
            if (tr.fromState == entryIdx) { entryHasTransition = true; break; }

        if (entryIdx >= 0 && !entryHasTransition)
        {
            AnimTransition tr;
            tr.fromState  = entryIdx;
            tr.toState    = (int)layer->states.size() - 1;
            tr.duration   = 0.0f;
            tr.hasExitTime = false;
            layer->transitions.push_back(tr);
        }
    }

    // pick the first clip for the animator so it has something to show
    if (animator.currentAnimationIndex < 0 && !animator.animations.empty())
        animator.currentAnimationIndex = 0;

    // absolutely do NOT auto-play. let the user do that.
    animator.isPlaying = false;

    return result;
}

// Async import - spawn a thread to load without blocking
void AnimationImporter::DoImport(AsyncTask& task)
{
    task.result = Import(task.filePath, *task.animator, task.scaleFactor, true);
    std::lock_guard<std::mutex> lk(s_asyncMutex);
    task.done = true;
}

void AnimationImporter::ImportAsync(
    const std::string&                   filePath,
    Animator&                            animator,
    std::function<void(FbxImportResult)> onDone,
    float                                scaleFactor)
{
    AsyncTask task;
    task.filePath    = filePath;
    task.animator    = &animator;
    task.scaleFactor = scaleFactor;
    task.callback    = std::move(onDone);
    s_pending.push_back(std::move(task));

    std::thread([](AsyncTask* t){ DoImport(*t); }, &s_pending.back()).detach();
}

void AnimationImporter::PollAsync()
{
    std::lock_guard<std::mutex> lk(s_asyncMutex);
    for (auto& t : s_pending)
    {
        if (t.done && t.callback)
        {
            t.callback(t.result);
            t.callback = nullptr;
        }
    }
    s_pending.erase(
        std::remove_if(s_pending.begin(), s_pending.end(),
            [](const AsyncTask& t){ return t.done && !t.callback; }),
        s_pending.end());
}

// Clip utilities - trim/resample/scale operations
std::vector<std::string> AnimationImporter::ExtractBoneNames(const std::string& filePath)
{
    std::vector<std::string> bones;
    Assimp::Importer imp;
    const aiScene* scene = imp.ReadFile(filePath, aiProcess_PopulateArmatureData);
    if (!scene) return bones;
    for (unsigned int m = 0; m < scene->mNumMeshes; m++)
    {
        auto* mesh = scene->mMeshes[m];
        for (unsigned int b = 0; b < mesh->mNumBones; b++)
            bones.push_back(mesh->mBones[b]->mName.C_Str());
    }
    std::sort(bones.begin(), bones.end());
    bones.erase(std::unique(bones.begin(), bones.end()), bones.end());
    return bones;
}

void AnimationImporter::TrimClip(Animation& clip, float startTime, float endTime)
{
    endTime = std::min(endTime, clip.duration);
    for (auto& track : clip.tracks)
    {
        std::vector<AnimationKeyframe> kept;
        for (auto& kf : track.keyframes)
        {
            if (kf.time >= startTime && kf.time <= endTime)
            {
                AnimationKeyframe n = kf;
                n.time -= startTime;
                kept.push_back(n);
            }
        }
        track.keyframes = std::move(kept);
    }
    clip.duration = endTime - startTime;
}

void AnimationImporter::ResampleClip(Animation& clip, float targetFps)
{
    float step = 1.0f / targetFps;
    for (auto& track : clip.tracks)
    {
        std::vector<AnimationKeyframe> resampled;
        for (float t = 0.0f; t <= clip.duration + 0.001f; t += step)
        {
            float clampedT = std::min(t, clip.duration);
            AnimationKeyframe kf;
            kf.time  = clampedT;
            kf.scale = { 1.f, 1.f, 1.f };

            auto& kfs = track.keyframes;
            if (kfs.empty()) { resampled.push_back(kf); continue; }

            // Correct bracket search
            int lo = 0;
            for (int i = 0; i + 1 < (int)kfs.size(); i++)
            {
                if (kfs[i].time <= clampedT) lo = i;
                else break;
            }
            int hi = std::min(lo + 1, (int)kfs.size() - 1);

            if (lo == hi)
            {
                kf.position = kfs[lo].position;
                kf.rotation = kfs[lo].rotation;
                kf.scale    = kfs[lo].scale;
            }
            else
            {
                float span  = kfs[hi].time - kfs[lo].time;
                float alpha = (span > 0.0001f)
                    ? glm::clamp((clampedT - kfs[lo].time) / span, 0.f, 1.f) : 0.f;
                kf.position = glm::mix(kfs[lo].position, kfs[hi].position, alpha);
                kf.rotation = glm::slerp(kfs[lo].rotation, kfs[hi].rotation, alpha);
                kf.scale    = glm::mix(kfs[lo].scale,     kfs[hi].scale,     alpha);
            }
            resampled.push_back(kf);
        }
        track.keyframes = std::move(resampled);
    }
}

void AnimationImporter::ScaleClip(Animation& clip, float scale)
{
    for (auto& track : clip.tracks)
        for (auto& kf : track.keyframes)
            kf.position *= scale;
}

void AnimationImporter::ReverseClip(Animation& clip)
{
    for (auto& track : clip.tracks)
    {
        std::reverse(track.keyframes.begin(), track.keyframes.end());
        for (auto& kf : track.keyframes)
            kf.time = clip.duration - kf.time;
    }
}

Animation AnimationImporter::LoopedVariant(const Animation& src, int repeatCount)
{
    Animation out = src;
    for (int r = 1; r < repeatCount; r++)
    {
        float offset = src.duration * r;
        for (int ti = 0; ti < (int)src.tracks.size(); ti++)
            for (auto kf : src.tracks[ti].keyframes)
            {
                kf.time += offset;
                out.tracks[ti].keyframes.push_back(kf);
            }
    }
    out.duration = src.duration * repeatCount;
    out.name     = src.name + "_x" + std::to_string(repeatCount);
    return out;
}

//export to json - because why not. this is a hand-written JSON exporter, so no external library needed. it's just for debugging and testing anyway.
bool AnimationImporter::ExportClipToJson(const Animation& clip, const std::string& outPath)
{
    std::ofstream f(outPath);
    if (!f.is_open())
    {
        LOG_ERROR("ExportClipToJson: cannot open: " + outPath);
        return false;
    }

    // Hand-written JSON — no external library needed
    f << "{\n";
    f << "  \"name\": \"" << clip.name << "\",\n";
    f << "  \"duration\": " << clip.duration << ",\n";
    f << "  \"tracks\": [\n";

    for (int ti = 0; ti < (int)clip.tracks.size(); ti++)
    {
        const auto& track = clip.tracks[ti];
        f << "    {\n";
        f << "      \"bone\": \"" << track.boneName << "\",\n";
        f << "      \"keys\": [\n";

        for (int ki = 0; ki < (int)track.keyframes.size(); ki++)
        {
            const auto& kf = track.keyframes[ki];
            f << "        {";
            f << " \"t\": "   << kf.time << ",";
            f << " \"px\": "  << kf.position.x << ", \"py\": " << kf.position.y << ", \"pz\": " << kf.position.z << ",";
            f << " \"rw\": "  << kf.rotation.w << ", \"rx\": " << kf.rotation.x << ", \"ry\": " << kf.rotation.y << ", \"rz\": " << kf.rotation.z << ",";
            f << " \"sx\": "  << kf.scale.x    << ", \"sy\": " << kf.scale.y    << ", \"sz\": " << kf.scale.z;
            f << " }";
            if (ki + 1 < (int)track.keyframes.size()) f << ",";
            f << "\n";
        }

        f << "      ]\n";
        f << "    }";
        if (ti + 1 < (int)clip.tracks.size()) f << ",";
        f << "\n";
    }

    f << "  ]\n";
    f << "}\n";

    LOG_SUCCESS("Exported clip: " + clip.name + " → " + outPath);
    return true;
}