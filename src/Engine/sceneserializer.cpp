// yeah dwag i wint gona write this entire shit 

#include "sceneserializer.h"
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "resources.h"
#include "scriptManager.h"
#include "modelloader.h"
#include "LightComponent.h"
#include "AnimationWorkspace.h"
#include "audioSystem.h"
#include "components.h"

using json = nlohmann::json;
using namespace std;

static string SidecarPath(const string& scenePath, const string& suffix)
{
    size_t dot = scenePath.find_last_of('.');
    string base = (dot != string::npos) ? scenePath.substr(0, dot) : scenePath;
    return base + suffix;
}

// =============================================================================
//  SAVE SCENE
// =============================================================================
bool SceneSerializer::SaveScene(const string& filepath,
                                 entt::registry* registry,
                                 Renderer* renderer)
{
    json j;
    j["version"]  = 4;
    j["entities"] = json::array();

    vector<entt::entity> ordered;
    ordered.reserve(renderer->entities.size() + 64);
    for (auto e : renderer->entities)
        if (registry->valid(e)) ordered.push_back(e);

    auto allT = registry->view<Transform>();
    for (auto e : allT)
        if (find(ordered.begin(), ordered.end(), e) == ordered.end())
            ordered.push_back(e);

    map<entt::entity, int> eToIdx;
    for (int i = 0; i < (int)ordered.size(); i++)
        eToIdx[ordered[i]] = i;

    for (auto entity : ordered)
    {
        json eJson;
        eJson["stableIdx"] = eToIdx[entity];

        if (registry->all_of<Name>(entity))
            eJson["name"] = registry->get<Name>(entity).value;

        if (registry->all_of<Transform>(entity)) {
            auto& t = registry->get<Transform>(entity);
            eJson["transform"]["pos"]   = { t.pos.x,   t.pos.y,   t.pos.z   };
            eJson["transform"]["rot"]   = { t.rot.w,   t.rot.x,   t.rot.y,   t.rot.z };
            eJson["transform"]["scale"] = { t.scale.x, t.scale.y, t.scale.z };
        }

        // [FIX-01] Reads path fields from Material struct.
        // These are only populated if you applied the inspector patch above.
        if (registry->all_of<Material>(entity)) {
            auto& m = registry->get<Material>(entity);
            eJson["material"]["color"]        = { m.color.x, m.color.y, m.color.z };
            eJson["material"]["roughness"]    = m.roughness;
            eJson["material"]["metalness"]    = m.metalness;
            eJson["material"]["emissive"]     = m.emissive;
            eJson["material"]["diffusePath"]  = m.diffusePath;
            eJson["material"]["normalPath"]   = m.normalPath;
            eJson["material"]["roughMetPath"] = m.roughMetPath;
            eJson["material"]["emissivePath"] = m.emissivePath;
        }

        if (registry->all_of<Mesh>(entity)) {
            auto& mesh = registry->get<Mesh>(entity);
            string type = "custom";
            if      (mesh.VAO == renderer->cubeVAO)  type = "cube";
            else if (mesh.VAO == renderer->planeVAO) type = "plane";
            eJson["mesh"]["type"]        = type;
            eJson["mesh"]["vertexCount"] = mesh.vertexCount;
            eJson["mesh"]["useIndices"]  = mesh.useIndices;
        }

        if (registry->all_of<ModelPath>(entity)) {
            auto& mp = registry->get<ModelPath>(entity);
            eJson["modelPath"]["path"]  = mp.path;
            eJson["modelPath"]["scale"] = mp.scale;
        }

        if (registry->all_of<Collider>(entity)) {
            auto& col = registry->get<Collider>(entity);
            eJson["collider"]["offset"]    = { col.offset.x,  col.offset.y,  col.offset.z  };
            eJson["collider"]["extents"]   = { col.extents.x, col.extents.y, col.extents.z };
            eJson["collider"]["isTrigger"] = col.isTrigger;
        }

        if (registry->all_of<Rigidbody>(entity)) {
            auto& rb = registry->get<Rigidbody>(entity);
            eJson["rigidbody"]["velocity"]        = { rb.velocity.x,     rb.velocity.y,     rb.velocity.z     };
            eJson["rigidbody"]["acceleration"]    = { rb.acceleration.x, rb.acceleration.y, rb.acceleration.z };
            eJson["rigidbody"]["mass"]            = rb.mass;
            eJson["rigidbody"]["useGravity"]      = rb.useGravity;
            eJson["rigidbody"]["isKinematic"]     = rb.isKinematic;
            eJson["rigidbody"]["freezeRotationX"] = rb.freezeRotationX;
            eJson["rigidbody"]["freezeRotationY"] = rb.freezeRotationY;
            eJson["rigidbody"]["freezeRotationZ"] = rb.freezeRotationZ;
        }

        // [FIX-03] All LightComponent fields
        if (registry->all_of<LightComponent>(entity)) {
            auto& lc = registry->get<LightComponent>(entity);
            eJson["light"]["type"]        = (int)lc.type;
            eJson["light"]["color"]       = { lc.color.x, lc.color.y, lc.color.z };
            eJson["light"]["intensity"]   = lc.intensity;
            eJson["light"]["range"]       = lc.range;
            eJson["light"]["castShadow"]  = lc.castShadow;
            eJson["light"]["innerCutoff"] = lc.innerCutoff;
            eJson["light"]["outerCutoff"] = lc.outerCutoff;
            eJson["light"]["constant"]    = lc.constant;
            eJson["light"]["linear"]      = lc.linear;
            eJson["light"]["quadratic"]   = lc.quadratic;
            eJson["light"]["lightSize"]   = lc.lightSize;
        }

        if (registry->all_of<CameraComponent>(entity)) {
            auto& cam = registry->get<CameraComponent>(entity);
            eJson["camera"]["fov"]       = cam.fov;
            eJson["camera"]["nearPlane"] = cam.nearPlane;
            eJson["camera"]["farPlane"]  = cam.farPlane;
            eJson["camera"]["isActive"]  = cam.isActive;
        }

        // [FIX-02] AudioComponent — was completely missing
        if (registry->all_of<AudioSource>(entity)) {
    auto& ac = registry->get<AudioSource>(entity);
    eJson["audio"]["filePath"]   = ac.filePath;
    eJson["audio"]["volume"]     = ac.volume;
    eJson["audio"]["pitch"]      = ac.pitch;
    eJson["audio"]["loop"]       = ac.loop;
    eJson["audio"]["playOnAwake"]= ac.playOnAwake;
    eJson["audio"]["spatial"]    = ac.spatial;
    eJson["audio"]["bus"]        = (int)ac.bus;
}

        if (registry->all_of<Animator>(entity)) {
            auto& anim = registry->get<Animator>(entity);
            eJson["animator"]["currentIndex"] = anim.currentAnimationIndex;
            eJson["animator"]["currentTime"]  = anim.currentTime;
            eJson["animator"]["isPlaying"]    = anim.isPlaying;
            eJson["animator"]["looping"]      = anim.looping;
            eJson["animator"]["speed"]        = anim.speed;
            json clipsArr = json::array();
            for (auto& clip : anim.animations) {
                json cj;
                cj["name"]     = clip.name;
                cj["duration"] = clip.duration;
                json tracksArr = json::array();
                for (auto& track : clip.tracks) {
                    json tj;
                    tj["boneName"] = track.boneName;
                    json kfArr = json::array();
                    for (auto& kf : track.keyframes) {
                        json kj;
                        kj["time"] = kf.time;
                        kj["pos"]  = { kf.position.x, kf.position.y, kf.position.z };
                        kj["rot"]  = { kf.rotation.w, kf.rotation.x, kf.rotation.y, kf.rotation.z };
                        kj["scl"]  = { kf.scale.x,    kf.scale.y,    kf.scale.z    };
                        kfArr.push_back(kj);
                    }
                    tj["keyframes"] = kfArr;
                    tracksArr.push_back(tj);
                }
                cj["tracks"] = tracksArr;
                clipsArr.push_back(cj);
            }
            eJson["animator"]["clips"] = clipsArr;
        }

        if (registry->all_of<Bone>(entity)) {
            auto& bone = registry->get<Bone>(entity);
            eJson["bone"]["name"]      = bone.name;
            eJson["bone"]["boneIndex"] = bone.boneIndex;
            json mat16 = json::array();
            const float* mp2 = glm::value_ptr(bone.offset);
            for (int i = 0; i < 16; i++) mat16.push_back(mp2[i]);
            eJson["bone"]["offset"] = mat16;
        }

        if (registry->all_of<Parent>(entity)) {
            auto& par = registry->get<Parent>(entity);
            if (registry->valid(par.entity) && eToIdx.count(par.entity))
                eJson["parentIdx"] = eToIdx[par.entity];
        }
        if (registry->all_of<Children>(entity)) {
            json childArr = json::array();
            for (auto c : registry->get<Children>(entity).list)
                if (registry->valid(c) && eToIdx.count(c))
                    childArr.push_back(eToIdx[c]);
            eJson["childrenIdx"] = childArr;
        }
        if (registry->all_of<LocalOffset>(entity)) {
            auto& lo = registry->get<LocalOffset>(entity);
            eJson["localOffset"]["pos"]   = { lo.pos.x,   lo.pos.y,   lo.pos.z   };
            eJson["localOffset"]["rot"]   = { lo.rot.w,   lo.rot.x,   lo.rot.y,   lo.rot.z };
            eJson["localOffset"]["scale"] = { lo.scale.x, lo.scale.y, lo.scale.z };
        }

        if (registry->all_of<ScriptComponent>(entity)) {
            auto& sc = registry->get<ScriptComponent>(entity);
            json scriptArr = json::array();
            for (auto& sp : sc.scriptPaths) scriptArr.push_back(sp);
            eJson["scripts"] = scriptArr;
        }

        j["entities"].push_back(eJson);
    }

    ofstream file(filepath);
    if (!file.is_open()) {
        cerr << "[ERROR] Cannot open file for writing: " << filepath << endl;
        return false;
    }
    file << j.dump(4);
    file.close();

    // [FIX-07] Auto-save audio asset list
    SaveAudioAssets(SidecarPath(filepath, ".audioassets.json"));

    cout << "[SUCCESS] Scene saved: " << filepath
         << "  (" << ordered.size() << " entities)" << endl;
    return true;
}

// =============================================================================
//  LOAD SCENE
// =============================================================================
bool SceneSerializer::LoadScene(const string& filepath,
                                 entt::registry* registry,
                                 Renderer* renderer)
{
    ifstream file(filepath);
    if (!file.is_open()) {
        cerr << "[ERROR] Cannot open file: " << filepath << endl;
        return false;
    }
    json j;
    try { file >> j; }
    catch (exception& e) {
        cerr << "[ERROR] JSON parse error: " << e.what() << endl;
        return false;
    }
    file.close();

    registry->clear();
    renderer->entities.clear();

    vector<entt::entity> idxToEntity;
    idxToEntity.reserve(j["entities"].size());

    for (auto& ej : j["entities"])
    {
        auto e = registry->create();
        idxToEntity.push_back(e);

        if (ej.contains("name"))
            registry->emplace<Name>(e, Name{ ej["name"].get<string>() });

        if (ej.contains("transform")) {
            auto& tj = ej["transform"];
            glm::vec3 pos(tj["pos"][0],   tj["pos"][1],   tj["pos"][2]);
            glm::quat rot(tj["rot"][0],   tj["rot"][1],   tj["rot"][2],   tj["rot"][3]);
            glm::vec3 scl(tj["scale"][0], tj["scale"][1], tj["scale"][2]);
            registry->emplace<Transform>(e, Transform{ pos, rot, scl });
        }

        if (ej.contains("material")) {
            auto& mj = ej["material"];
            Material mat;
            mat.shader       = renderer->objProg;
            mat.color        = glm::vec3(mj["color"][0], mj["color"][1], mj["color"][2]);
            mat.roughness    = mj.value("roughness",    0.5f);
            mat.metalness    = mj.value("metalness",    0.0f);
            mat.emissive     = mj.value("emissive",     0.0f);
            mat.diffusePath  = mj.value("diffusePath",  "");
            mat.normalPath   = mj.value("normalPath",   "");
            mat.roughMetPath = mj.value("roughMetPath", "");
            mat.emissivePath = mj.value("emissivePath", "");
            if (!mat.diffusePath.empty())  mat.diffuseTex  = LoadTextureFromFile(mat.diffusePath.c_str());
            if (!mat.normalPath.empty())   mat.normalTex   = LoadTextureFromFile(mat.normalPath.c_str());
            if (!mat.roughMetPath.empty()) mat.roughMetTex = LoadTextureFromFile(mat.roughMetPath.c_str());
            if (!mat.emissivePath.empty()) mat.emissiveTex = LoadTextureFromFile(mat.emissivePath.c_str());
            registry->emplace<Material>(e, mat);
        }

        if (ej.contains("mesh")) {
            auto& meshJ = ej["mesh"];
            string       type   = meshJ.value("type", "cube");
            int          vcount = meshJ.value("vertexCount", 36);
            // Accept both "useIndices" (v4) and "isCustom" (v3) key names
            bool         useIdx = meshJ.value("useIndices", meshJ.value("isCustom", false));
            unsigned int vao    = (type == "plane") ? renderer->planeVAO : renderer->cubeVAO;
            registry->emplace<Mesh>(e, Mesh{ vao, vcount, useIdx });
        }

        if (ej.contains("modelPath")) {
            string mpath = ej["modelPath"].value("path",  "");
            float  mscl  = ej["modelPath"].value("scale", 1.0f);
            registry->emplace<ModelPath>(e, ModelPath{ mpath, mscl });
            if (!mpath.empty()) {
                Model loaded = ModelLoader::LoadModel(mpath);
                if (loaded.IsValid() && !loaded.meshes.empty()) {
                    if (registry->all_of<Mesh>(e)) registry->erase<Mesh>(e);
                    auto& fm = loaded.meshes[0];
                    registry->emplace<Mesh>(e, Mesh{ fm.VAO, (int)fm.indices.size(), true });
                    if (registry->all_of<Material>(e)) {
                        auto& mat = registry->get<Material>(e);
                        if (mat.diffuseTex == 0) mat.diffuseTex = fm.textureID;
                        if (mat.normalTex  == 0) mat.normalTex  = fm.normalMapID;
                    }
                    for (size_t mi = 1; mi < loaded.meshes.size(); mi++) {
                        auto& md   = loaded.meshes[mi];
                        auto  xtra = registry->create();
                        if (registry->all_of<Transform>(e))
                            registry->emplace<Transform>(xtra, registry->get<Transform>(e));
                        registry->emplace<Mesh>(xtra, Mesh{ md.VAO, (int)md.indices.size(), true });
                        Material xm; xm.shader = renderer->objProg;
                        xm.color = md.diffuseColor;
                        xm.diffuseTex = md.textureID;
                        xm.normalTex  = md.normalMapID;
                        registry->emplace<Material>(xtra, xm);
                        renderer->entities.push_back(xtra);
                    }
                    cout << "[SUCCESS] Reloaded model: " << mpath << endl;
                } else {
                    cerr << "[WARNING] Could not reload model: " << mpath << endl;
                }
            }
        }

        if (ej.contains("collider")) {
            auto& cj = ej["collider"];
            glm::vec3 off(cj["offset"][0],  cj["offset"][1],  cj["offset"][2]);
            glm::vec3 ext(cj["extents"][0], cj["extents"][1], cj["extents"][2]);
            registry->emplace<Collider>(e, Collider{ off, ext, cj.value("isTrigger", false) });
        }

        // [FIX-06] Accept both old (v3) and new key names for freeze rotation
        if (ej.contains("rigidbody")) {
            auto& rj = ej["rigidbody"];
            Rigidbody rb;
            rb.velocity        = glm::vec3(rj["velocity"][0],     rj["velocity"][1],     rj["velocity"][2]);
            rb.acceleration    = glm::vec3(rj["acceleration"][0], rj["acceleration"][1], rj["acceleration"][2]);
            rb.mass            = rj.value("mass",         1.0f);
            rb.useGravity      = rj.value("useGravity",   true);
            rb.isKinematic     = rj.value("isKinematic",  false);
            rb.freezeRotationX = rj.value("freezeRotationX", rj.value("freezeRotX", false));
            rb.freezeRotationY = rj.value("freezeRotationY", rj.value("freezeRotY", false));
            rb.freezeRotationZ = rj.value("freezeRotationZ", rj.value("freezeRotZ", false));
            registry->emplace<Rigidbody>(e, rb);
        }

        // [FIX-03] All light fields
        if (ej.contains("light")) {
            auto& lj = ej["light"];
            LightComponent lc;
            lc.type        = (LightType)lj.value("type",       0);
            lc.color       = glm::vec3(lj["color"][0], lj["color"][1], lj["color"][2]);
            lc.intensity   = lj.value("intensity",    1.0f);
            lc.range       = lj.value("range",        10.0f);
            lc.castShadow  = lj.value("castShadow",   false);
            lc.innerCutoff = lj.value("innerCutoff",  0.97f);
            lc.outerCutoff = lj.value("outerCutoff",  0.93f);
            lc.constant    = lj.value("constant",     1.0f);
            lc.linear      = lj.value("linear",       0.09f);
            lc.quadratic   = lj.value("quadratic",    0.032f);
            lc.lightSize   = lj.value("lightSize",    1.0f);
            registry->emplace<LightComponent>(e, lc);
        }

        if (ej.contains("camera")) {
            auto& cj = ej["camera"];
            registry->emplace<CameraComponent>(e, CameraComponent{
                cj.value("fov",       45.0f),
                cj.value("nearPlane", 0.1f),
                cj.value("farPlane",  1000.0f),
                cj.value("isActive",  true)
            });
        }

        // [FIX-02] AudioComponent
        if (ej.contains("audio")) {
    auto& aj = ej["audio"];
    AudioSource ac;
    ac.filePath    = aj.value("filePath",    "");
    ac.volume      = aj.value("volume",      1.0f);
    ac.pitch       = aj.value("pitch",       1.0f);
    ac.loop        = aj.value("loop",        false);
    ac.playOnAwake = aj.value("playOnAwake", aj.value("playOnStart", false));
    ac.spatial     = aj.value("spatial",     false);
    ac.bus         = (STUPA::AudioBus)aj.value("bus", (int)STUPA::AudioBus::SFX);
    if (!ac.filePath.empty()) {
        auto& audio = STUPA::AudioSystem::getInstance();
        if (audio.isInitialized())
            ac.assetHandle = audio.load(ac.filePath);
    }
    strncpy(ac.filePathBuf, ac.filePath.c_str(), 511);
    registry->emplace<AudioSource>(e, ac);
}

        if (ej.contains("animator")) {
            auto& aj = ej["animator"];
            Animator anim;
            anim.currentAnimationIndex = aj.value("currentIndex", -1);
            anim.currentTime           = aj.value("currentTime",  0.0f);
            anim.isPlaying             = false;
            anim.looping               = aj.value("looping", true);
            anim.speed                 = aj.value("speed",   1.0f);
            if (aj.contains("clips")) {
                for (auto& cj2 : aj["clips"]) {
                    Animation clip;
                    clip.name     = cj2.value("name",     "clip");
                    clip.duration = cj2.value("duration", 1.0f);
                    if (cj2.contains("tracks")) {
                        for (auto& tj2 : cj2["tracks"]) {
                            AnimationTrack track;
                            track.boneName = tj2.value("boneName", "bone");
                            if (tj2.contains("keyframes")) {
                                for (auto& kj2 : tj2["keyframes"]) {
                                    AnimationKeyframe kf;
                                    kf.time     = kj2.value("time", 0.0f);
                                    kf.position = glm::vec3(kj2["pos"][0], kj2["pos"][1], kj2["pos"][2]);
                                    kf.rotation = glm::quat(kj2["rot"][0], kj2["rot"][1], kj2["rot"][2], kj2["rot"][3]);
                                    kf.scale    = glm::vec3(kj2["scl"][0], kj2["scl"][1], kj2["scl"][2]);
                                    track.keyframes.push_back(kf);
                                }
                            }
                            clip.tracks.push_back(track);
                        }
                    }
                    anim.animations.push_back(clip);
                }
            }
            registry->emplace<Animator>(e, anim);
        }

        if (ej.contains("bone")) {
            auto& bj = ej["bone"];
            Bone bone;
            bone.name      = bj.value("name",      "");
            bone.boneIndex = bj.value("boneIndex",  0);
            if (bj.contains("offset")) {
                float mat16[16];
                for (int i = 0; i < 16; i++) mat16[i] = bj["offset"][i];
                bone.offset = glm::make_mat4(mat16);
            }
            registry->emplace<Bone>(e, bone);
        }

        if (ej.contains("localOffset")) {
            auto& loj = ej["localOffset"];
            glm::vec3 pos(loj["pos"][0],   loj["pos"][1],   loj["pos"][2]);
            glm::quat rot(loj["rot"][0],   loj["rot"][1],   loj["rot"][2], loj["rot"][3]);
            glm::vec3 scl(loj["scale"][0], loj["scale"][1], loj["scale"][2]);
            registry->emplace<LocalOffset>(e, LocalOffset{ pos, rot, scl });
        }

        if (ej.contains("scripts")) {
            ScriptComponent sc;
            for (auto& sn : ej["scripts"]) {
                string name = sn.get<string>();
                auto script = ScriptManager::Instance().CreateScript(name);
                if (script) {
                    script->SetEntity(e, registry);
                    sc.scripts.push_back(std::move(script));
                    sc.scriptPaths.push_back(name);
                } else {
                    cerr << "[WARNING] Script not found: " << name << endl;
                }
            }
            sc.initialized = false;
            registry->emplace<ScriptComponent>(e, std::move(sc));
        }

        renderer->entities.push_back(e);
    }

    // PASS 2: hierarchy
    int idx = 0;
    for (auto& ej : j["entities"]) {
        if (idx >= (int)idxToEntity.size()) break;
        entt::entity e = idxToEntity[idx++];
        if (ej.contains("parentIdx")) {
            int pIdx = ej["parentIdx"].get<int>();
            if (pIdx >= 0 && pIdx < (int)idxToEntity.size()) {
                entt::entity par = idxToEntity[pIdx];
                if (registry->valid(par)) {
                    registry->emplace_or_replace<Parent>(e, Parent{ par });
                    if (!registry->all_of<Children>(par))
                        registry->emplace<Children>(par, Children{});
                    auto& cl = registry->get<Children>(par).list;
                    if (find(cl.begin(), cl.end(), e) == cl.end())
                        cl.push_back(e);
                }
            }
        }
    }

    // [FIX-07] Reload audio assets
    LoadAudioAssets(SidecarPath(filepath, ".audioassets.json"));

    cout << "[SUCCESS] Scene loaded: " << filepath
         << "  (" << idxToEntity.size() << " entities)" << endl;
    return true;
}

// =============================================================================
//  EDITOR CAMERA  [FIX-05]
// =============================================================================
void SceneSerializer::SaveEditorCamera(const string& filepath, const Camera& cam)
{
    json j;
    j["pos"]   = { cam.pos.x,   cam.pos.y,   cam.pos.z   };
    j["front"] = { cam.front.x, cam.front.y, cam.front.z };
    j["yaw"]   = cam.yaw;
    j["pitch"] = cam.pitch;
    j["fov"]   = cam.fov;
    ofstream f(filepath);
    if (f.is_open()) { f << j.dump(2); f.close(); }
}

void SceneSerializer::LoadEditorCamera(const string& filepath, Camera& cam)
{
    ifstream f(filepath);
    if (!f.is_open()) return;
    json j;
    try { f >> j; f.close(); } catch (...) { return; }
    if (j.contains("pos"))
        cam.pos = glm::vec3(j["pos"][0], j["pos"][1], j["pos"][2]);
    if (j.contains("front"))
        cam.front = glm::normalize(glm::vec3(j["front"][0], j["front"][1], j["front"][2]));
    cam.yaw   = j.value("yaw",   -90.0f);
    cam.pitch = j.value("pitch",   0.0f);
    cam.fov   = j.value("fov",    60.0f);
    cam.updateFront();
}

// =============================================================================
//  AUDIO ASSET LIBRARY  [FIX-07]
// =============================================================================
void SceneSerializer::SaveAudioAssets(const string& filepath)
{
    auto& audio = STUPA::AudioSystem::getInstance();
    if (!audio.isInitialized()) return;
    json j;
    j["assets"] = json::array();
    for (auto& [handle, asset] : audio.getAssets())
        j["assets"].push_back(asset.filePath);
    ofstream f(filepath);
    if (f.is_open()) { f << j.dump(2); f.close(); }
}

void SceneSerializer::LoadAudioAssets(const string& filepath)
{
    ifstream f(filepath);
    if (!f.is_open()) return;
    json j;
    try { f >> j; f.close(); } catch (...) { return; }
    auto& audio = STUPA::AudioSystem::getInstance();
    if (!audio.isInitialized()) return;
    if (j.contains("assets"))
        for (auto& pathJ : j["assets"]) {
            string path = pathJ.get<string>();
            if (!path.empty()) audio.load(path);
        }
}

// =============================================================================
//  MATERIAL LIBRARY  [FIX-04]
// =============================================================================
void SceneSerializer::SaveMatLib(const string& filepath,
                                  const vector<SerializedMatEntry>& lib)
{
    json j;
    j["materials"] = json::array();
    for (auto& me : lib) {
        json mj;
        mj["name"]          = me.name;
        mj["color"]         = { me.color.x, me.color.y, me.color.z };
        mj["roughness"]     = me.roughness;
        mj["metalness"]     = me.metalness;
        mj["emissive"]      = me.emissive;
        mj["diffusePath"]   = me.diffusePath;
        mj["normalPath"]    = me.normalPath;
        mj["roughMetPath"]  = me.roughMetPath;
        mj["emissivePath"]  = me.emissivePath;
        mj["shaderVariant"] = me.shaderVariant;
        mj["shaderPath"]    = me.shaderPath;
        j["materials"].push_back(mj);
    }
    ofstream f(filepath);
    if (f.is_open()) {
        f << j.dump(4); f.close();
        cout << "[SUCCESS] Mat lib saved: " << filepath
             << "  (" << lib.size() << " materials)" << endl;
    }
}

void SceneSerializer::LoadMatLib(const string& filepath,
                                  vector<SerializedMatEntry>& lib,
                                  Renderer* renderer)
{
    ifstream f(filepath);
    if (!f.is_open()) return;
    json j;
    try { f >> j; f.close(); } catch (...) { return; }
    lib.clear();
    if (!j.contains("materials")) return;
    for (auto& mj : j["materials"]) {
        SerializedMatEntry me;
        me.name          = mj.value("name",         "Material");
        me.color         = glm::vec3(mj["color"][0], mj["color"][1], mj["color"][2]);
        me.roughness     = mj.value("roughness",     0.5f);
        me.metalness     = mj.value("metalness",     0.0f);
        me.emissive      = mj.value("emissive",      0.0f);
        me.diffusePath   = mj.value("diffusePath",   "");
        me.normalPath    = mj.value("normalPath",    "");
        me.roughMetPath  = mj.value("roughMetPath",  "");
        me.emissivePath  = mj.value("emissivePath",  "");
        me.shaderVariant = mj.value("shaderVariant", 0);
        me.shaderPath    = mj.value("shaderPath",    "");
        if (!me.diffusePath.empty())  me.diffuseTex  = LoadTextureFromFile(me.diffusePath.c_str());
        if (!me.normalPath.empty())   me.normalTex   = LoadTextureFromFile(me.normalPath.c_str());
        if (!me.roughMetPath.empty()) me.roughMetTex = LoadTextureFromFile(me.roughMetPath.c_str());
        if (!me.emissivePath.empty()) me.emissiveTex = LoadTextureFromFile(me.emissivePath.c_str());
        if (renderer) me.prog = renderer->objProg;
        lib.push_back(me);
    }
    cout << "[SUCCESS] Mat lib loaded: " << filepath
         << "  (" << lib.size() << " materials)" << endl;
}