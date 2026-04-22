// STUPA ENGINE v0.2.3 - Animation Importer
// yeah you're reading this at 3am aren't you
#pragma once
#include "logger.h"
#include "components.h"
#include "AnimationStateMachine.h"
#include <string>
#include <vector>
#include <functional>

class AnimationImporter {
public:
    // actually loads an animation. crazy concept i know
    static FbxImportResult Import(
        const std::string& filePath,
        Animator&          animator,
        float              scaleFactor = 1.0f,
        bool               loopAll     = true);

    // loads animation AND creates controller states because apparently we need to do everything at once
    static FbxImportResult ImportWithController(
        const std::string&  filePath,
        Animator&           animator,
        AnimatorController& controller,
        float               scaleFactor = 1.0f);

    // async wrappers so we can load without freezing the whole damn engine
    static void ImportAsync(
        const std::string&                   filePath,
        Animator&                            animator,
        std::function<void(FbxImportResult)> onDone,
        float                                scaleFactor = 1.0f);

    // call this every frame to process queued imports. you better not forget.
    static void PollAsync();

    // grab bone names from a file. useful i guess
    static std::vector<std::string> ExtractBoneNames(const std::string& filePath);

    static void TrimClip    (Animation& clip, float startTime, float endTime);
    static void ResampleClip(Animation& clip, float targetFps);
    static void ScaleClip   (Animation& clip, float scale);
    static void ReverseClip (Animation& clip);
    static Animation LoopedVariant(const Animation& src, int repeatCount);

    // export to json because who doesn't love json at 4 in the morning
    static bool ExportClipToJson(const Animation& clip, const std::string& outPath);

private:
    struct AsyncTask {
        std::string filePath;
        Animator*   animator    = nullptr;
        float       scaleFactor = 1.0f;
        std::function<void(FbxImportResult)> callback;
        FbxImportResult result;
        bool done = false;
    };
    static std::vector<AsyncTask> s_pending;

    static void DoImport(AsyncTask& task);

    static void ConvertAssimpAnim(
        struct aiAnimation*            aiAnim,
        Animator&                      animator,
        float                          scaleFactor,
        bool                           loop,
        FbxImportResult::ImportedClip& outClip);
};