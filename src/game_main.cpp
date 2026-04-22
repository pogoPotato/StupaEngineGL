//I finally seperated game and engine main so now u can have seperate game only without editor Ui
//update -- engine build is not wokring like the engine build button this was written by ai 
//cause main was fucked so i asked ai to remove all ui code 

#include <glad/glad.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <entt/entt.hpp>
#include <stb_image.h>

#include "renderer.h"
#include "components.h"
#include "shaders.h"
#include "resources.h"
#include "scenemanager.h"
#include "inputManager.h"
#include "modelloader.h"
#include "scriptManager.h"
#include "scriptSystem.h"
#include "sceneserializer.h"
#include "LightingSystem.h"
#include "AnimationSystem.h"
#include "audioSystem.h"
#include "DebugOverlay.h"


using namespace std;

float deltaTime = 0.0f, lastFrame = 0.0f;

string gameScenePath = "../Scenes/scene.json";

static constexpr int TEX_UNIT_DIFFUSE     = 0;
static constexpr int TEX_UNIT_NORMAL      = 1;
static constexpr int TEX_UNIT_ENV         = 2;
static constexpr int TEX_UNIT_ROUGH_MET   = 3;
static constexpr int TEX_UNIT_EMISSIVE    = 4;
static constexpr int TEX_UNIT_SSR         = 5;
static constexpr int TEX_UNIT_SHADOW_BASE = 6;
static constexpr int TEX_UNIT_DEPTH       = 10;

static const float halton2[8] = {0.500f,0.250f,0.750f,0.125f,0.625f,0.375f,0.875f,0.0625f};
static const float halton3[8] = {0.333f,0.667f,0.111f,0.444f,0.778f,0.222f,0.556f,0.889f };
static int taaFrame = 0;

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
    DebugOverlay::Get().SetScreenSize(width, height);
}

//view main for more info
void RegisterAllScripts()
{
    auto& sm = ScriptManager::Instance();
    //usecase -- sm.RegisterScript<ScriptName>("ScriptName");
}

int main(int argc, char** argv)
{
    if (argc > 1)
        gameScenePath = argv[1];

    cout << "[GAME] Starting STUPA Game Build..." << endl;
    cout << "[GAME] Scene: " << gameScenePath << endl;

    if (!glfwInit()) { cerr << "GLFW init failed" << endl; return -1; }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(1920, 1080, "STUPA Engine", nullptr, nullptr);
    if (!window) { cerr << "Window creation failed" << endl; glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    gInput.setupCallbacks(window);

    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    { cerr << "GLAD init failed" << endl; return -1; }

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);

    DebugOverlay::Get().Init(1920, 1080);

    auto& audio = STUPA::AudioSystem::getInstance();
    if (audio.init()) cout << "[GAME] Audio ready" << endl;
    else              cerr << "[GAME] Audio failed — continuing" << endl;

    Renderer renderer;
    renderer.objProg        = createProgram(objVS,    objFS);
    unsigned int depthProg  = createProgram(depthVS,  depthFS);
    unsigned int skyProg    = createProgram(skyVS,    skyFS);
    unsigned int simpleProg = createProgram(simpleVS, simpleFS);
    renderer.createGeometry();
    cout << "[GAME] Shaders ready" << endl;

    int renderW = 1920, renderH = 1080;
    unsigned int mainFBO       = 0;
    unsigned int mainColourTex = 0;
    unsigned int mainDepthTex  = 0;
    unsigned int ssrFBO[2]     = {0,0};
    unsigned int ssrTex[2]     = {0,0};
    int          ssrPing       = 0;
    glm::mat4    prevProjView  = glm::mat4(0.0f);

    auto createSSRFBO = [](unsigned int& fbo, unsigned int& tex, int w, int h) {
        if (fbo) { glDeleteFramebuffers(1,&fbo); glDeleteTextures(1,&tex); }
        glGenFramebuffers(1,&fbo);
        glBindFramebuffer(GL_FRAMEBUFFER,fbo);
        glGenTextures(1,&tex);
        glBindTexture(GL_TEXTURE_2D,tex);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGB16F,w,h,0,GL_RGB,GL_FLOAT,nullptr);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex,0);
        glBindFramebuffer(GL_FRAMEBUFFER,0);
    };

    auto createMainFBO = [&](int w, int h) {
        renderW = w; renderH = h;
        if (mainFBO) {
            glDeleteFramebuffers(1,&mainFBO);
            glDeleteTextures(1,&mainColourTex);
            glDeleteTextures(1,&mainDepthTex);
        }
        glGenFramebuffers(1,&mainFBO);
        glBindFramebuffer(GL_FRAMEBUFFER,mainFBO);

        glGenTextures(1,&mainColourTex);
        glBindTexture(GL_TEXTURE_2D,mainColourTex);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGB16F,w,h,0,GL_RGB,GL_FLOAT,nullptr);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,mainColourTex,0);

        glGenTextures(1,&mainDepthTex);
        glBindTexture(GL_TEXTURE_2D,mainDepthTex);
        glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT32F,w,h,0,GL_DEPTH_COMPONENT,GL_FLOAT,nullptr);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,mainDepthTex,0);

        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
            cerr << "[GAME] mainFBO incomplete!" << endl;
        glBindFramebuffer(GL_FRAMEBUFFER,0);

        createSSRFBO(ssrFBO[0],ssrTex[0],w,h);
        createSSRFBO(ssrFBO[1],ssrTex[1],w,h);
        prevProjView = glm::mat4(0.0f);
        taaFrame = 0;
    };

    { int fbW,fbH; glfwGetFramebufferSize(window,&fbW,&fbH); createMainFBO(fbW,fbH); }

    entt::registry registry;
    SceneManager sceneManager;
    LightingSystem lightingSystem;
    lightingSystem.Init();
    sceneManager.init(&registry, &renderer.camera, &renderer);
    RegisterAllScripts();

    cout << "[GAME] Loading: " << gameScenePath << endl;
    if (!SceneSerializer::LoadScene(gameScenePath, &registry, &renderer))
    {
        cerr << "[GAME] FAILED to load: " << gameScenePath << endl;
        auto ground = registry.create();
        registry.emplace<Transform>(ground, Transform{glm::vec3(0,-1,0),glm::quat(1,0,0,0),glm::vec3(10,1,10)});
        registry.emplace<Mesh>(ground, Mesh{renderer.planeVAO,6,false});
        Material gm; gm.color=glm::vec3(0.5f); gm.shader=renderer.objProg;
        registry.emplace<Material>(ground,gm);
        renderer.entities.push_back(ground);
        auto cube = registry.create();
        registry.emplace<Transform>(cube, Transform{glm::vec3(0,1,0),glm::quat(1,0,0,0),glm::vec3(1)});
        registry.emplace<Mesh>(cube, Mesh{renderer.cubeVAO,36,false});
        Material cm; cm.color=glm::vec3(1,0,0); cm.shader=renderer.objProg;
        registry.emplace<Material>(cube,cm);
        renderer.entities.push_back(cube);
    }
    cout << "[GAME] Entities loaded: " << renderer.entities.size() << endl;

    // Reset all scripts so OnCreate fires on first frame
    {
        auto sv = registry.view<ScriptComponent>();
        for (auto e : sv)
            registry.get<ScriptComponent>(e).initialized = false;
    }

    sceneManager.isPlayMode = true;
    cout << "[GAME] PLAY MODE active. ESC to quit." << endl;

    unsigned int skyTex = 0;
    bool hasSky = false, isHDRSky = false;
    // for linux comment them please
    vector<string> skyPaths = {
        "../Assets/Sky_Box/sky.hdr",         "../Assets/Sky_Box/sky.exr",
        "../Assets/Sky_Box/skybox.hdr",      "../Assets/Sky_Box/skybox.exr",
        "../Assets/Sky_Box/environment.hdr", "../Assets/Sky_Box/environment.exr",
        "../Assets/Sky_Box/sky.jpg",         "../Assets/Sky_Box/sky.png"
    };
    glGenTextures(1,&skyTex);
    glBindTexture(GL_TEXTURE_2D,skyTex);
    int sw,sh,sn;
    for (const auto& path : skyPaths) {
        stbi_set_flip_vertically_on_load(false);
        if (float* d = stbi_loadf(path.c_str(),&sw,&sh,&sn,0)) {
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGB16F,sw,sh,0,GL_RGB,GL_FLOAT,d);
            stbi_image_free(d); hasSky=true; isHDRSky=true;
            cout << "[GAME] Skybox: " << path << endl; break;
        }
        if (unsigned char* d = stbi_load(path.c_str(),&sw,&sh,&sn,0)) {
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,sw,sh,0,GL_RGB,GL_UNSIGNED_BYTE,d);
            stbi_image_free(d); hasSky=true; isHDRSky=false;
            cout << "[GAME] Skybox: " << path << endl; break;
        }
    }
    stbi_set_flip_vertically_on_load(false);
    if (hasSky) {
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glGenerateMipmap(GL_TEXTURE_2D);
    }

    cout << "[GAME] Entering main loop..." << endl;

    // ─────────────────────────────────────────────────────────────────────────
    // MAIN LOOP
    // ─────────────────────────────────────────────────────────────────────────
    while (!glfwWindowShouldClose(window))
    {
        float cf = (float)glfwGetTime();
        deltaTime = cf - lastFrame;
        lastFrame = cf;
        glfwPollEvents();
        gInput.update();

        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(window, true);

        audio.setListenerPosition(renderer.camera.pos.x, renderer.camera.pos.y, renderer.camera.pos.z);
        audio.setListenerDirection(renderer.camera.front.x, renderer.camera.front.y, renderer.camera.front.z);
        audio.update();

        {
            static bool f3Last = false;
            bool f3Now = glfwGetKey(window, GLFW_KEY_F3) == GLFW_PRESS;
            if (f3Now && !f3Last) {
                auto& dbg = DebugOverlay::Get();
                bool next = !dbg.showHUD;
                dbg.showHUD = dbg.showLines = dbg.showBoxes = dbg.showLabels = dbg.showEntityInfo = next;
            }
            f3Last = f3Now;
        }

        // ── Update order ─────────────────────────────────────────────────────
        // handleSceneLogic in play mode:
        //   step 1 — ensure physics bodies exist
        //   step 2 — intentionally skips scripts (they run below)
        //   step 3 — apply MovementCommands written by scripts to physics
        //   step 4 — physics step
        //   step 5 — hierarchy sync
        //   step 6 — animations
        //
        // ScriptSystem::Update runs AFTER handleSceneLogic so that:
        //   - scripts call SetPosition / SetRotation on transforms
        //   - scripts write MovementCommand
        //   - NEXT frame's handleSceneLogic step 3 picks up those commands
        //
        // DO NOT call handleCameraInput here — that is the editor fly-cam only.
        // Script execution integrated into playback (always in play mode for game_main)
        sceneManager.handleSceneLogic(deltaTime);
        ScriptSystem::Update(registry, deltaTime, sceneManager.isPlayMode);
        lightingSystem.Update(registry);
        AnimationSystem::Update(registry, deltaTime);

        // ── Sync renderer camera from active CameraComponent each frame ───────
        // PlayerMovement writes to the Transform of PlayerCamera entity.
        // The render loop uses renderer.camera. We bridge them here.
        for (auto camEnt : registry.view<Transform, CameraComponent>()) {
            auto& cc = registry.get<CameraComponent>(camEnt);
            if (!cc.isActive) continue;
            auto& ct = registry.get<Transform>(camEnt);
            renderer.camera.pos   = ct.pos;
            renderer.camera.fov   = cc.fov;
            renderer.camera.front = glm::normalize(ct.rot * glm::vec3(0.0f, 0.0f, -1.0f));
            renderer.camera.up    = ct.rot * glm::vec3(0.0f, 1.0f, 0.0f);
            break;
        }

        int display_w, display_h;
        glfwGetFramebufferSize(window, &display_w, &display_h);
        if (display_w != renderW || display_h != renderH)
            createMainFBO(display_w, display_h);

        glm::mat4 proj    = glm::perspective(glm::radians(renderer.camera.fov),
                                             (float)display_w / (float)display_h,
                                             0.1f, 1000.0f);
        glm::mat4 viewMat = glm::lookAt(renderer.camera.pos,
                                        renderer.camera.pos + renderer.camera.front,
                                        renderer.camera.up);

        DebugOverlay::Get().BeginFrame(deltaTime, viewMat, proj);

        int tapIdx = taaFrame & 7;
        glm::vec2 jitter(
            (halton2[tapIdx] - 0.5f) * 2.0f / (float)renderW,
            (halton3[tapIdx] - 0.5f) * 2.0f / (float)renderH
        );

        lightingSystem.RenderShadowPasses(registry, depthProg);

        int ssrRead = 1 - ssrPing;
        glBindFramebuffer(GL_FRAMEBUFFER, mainFBO);
        glViewport(0, 0, renderW, renderH);
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glDisable(GL_CULL_FACE);

        if (hasSky) {
            glActiveTexture(GL_TEXTURE0 + TEX_UNIT_ENV);
            glBindTexture(GL_TEXTURE_2D, skyTex);
        }
        glActiveTexture(GL_TEXTURE0 + TEX_UNIT_DEPTH);
        glBindTexture(GL_TEXTURE_2D, mainDepthTex);
        glActiveTexture(GL_TEXTURE0 + TEX_UNIT_SSR);
        glBindTexture(GL_TEXTURE_2D, ssrTex[ssrRead]);
        for (int si = 0; si < 4; si++) {
            glActiveTexture(GL_TEXTURE0 + TEX_UNIT_SHADOW_BASE + si);
            glBindTexture(GL_TEXTURE_2D, lightingSystem.GetShadowMapTexture(si));
        }

        lightingSystem.BindLightsToShader(renderer.objProg);

        registry.view<Transform, Mesh, Material>().each([&](Transform& t, Mesh& m, Material& mat)
        {
            glUseProgram(mat.shader);
            lightingSystem.BindLightsToShader(mat.shader);

            glUniform3fv(glGetUniformLocation(mat.shader,"viewPos"),      1, glm::value_ptr(renderer.camera.pos));
            glUniform3fv(glGetUniformLocation(mat.shader,"objectColor"),  1, glm::value_ptr(mat.color));

            glm::mat4 modelMat = t.getMatrix();
            glUniformMatrix4fv(glGetUniformLocation(mat.shader,"model"),      1,GL_FALSE,glm::value_ptr(modelMat));
            glUniformMatrix4fv(glGetUniformLocation(mat.shader,"view"),       1,GL_FALSE,glm::value_ptr(viewMat));
            glUniformMatrix4fv(glGetUniformLocation(mat.shader,"projection"), 1,GL_FALSE,glm::value_ptr(proj));

            glm::mat4 prevMVP = prevProjView * modelMat;
            glUniformMatrix4fv(glGetUniformLocation(mat.shader,"u_prevMVP"), 1,GL_FALSE,glm::value_ptr(prevMVP));
            glUniform1f(glGetUniformLocation(mat.shader,"u_time"),   cf);
            glUniform2f(glGetUniformLocation(mat.shader,"u_jitter"), jitter.x, jitter.y);

            glUniform1f(glGetUniformLocation(mat.shader,"roughness"), mat.roughness);
            glUniform1f(glGetUniformLocation(mat.shader,"metalness"), mat.metalness);
            glUniform1f(glGetUniformLocation(mat.shader,"emissive"),  mat.emissive);
            glUniform1f(glGetUniformLocation(mat.shader,"u_ao"),      1.0f);

            glUniform1f(glGetUniformLocation(mat.shader,"u_fogDensity"),       0.0f);
            glUniform1f(glGetUniformLocation(mat.shader,"u_fogHeightFalloff"), 0.3f);
            glUniform3f(glGetUniformLocation(mat.shader,"u_fogColor"),         0.5f,0.6f,0.7f);
            glUniform1f(glGetUniformLocation(mat.shader,"u_rimStrength"),      0.0f);
            glUniform3f(glGetUniformLocation(mat.shader,"u_rimColor"),         1.0f,1.0f,1.0f);
            glUniform1f(glGetUniformLocation(mat.shader,"u_vignetteStrength"), 0.0f);

            bool matHasSSR = (mat.roughness < 0.75f);
            glUniform1i(glGetUniformLocation(mat.shader,"hasSSR"),         matHasSSR?1:0);
            glUniform1f(glGetUniformLocation(mat.shader,"u_ssrStrength"),  matHasSSR?1.0f:0.0f);
            glUniform1f(glGetUniformLocation(mat.shader,"u_ssrStep"),      0.1f);
            glUniform1f(glGetUniformLocation(mat.shader,"u_ssrMaxDist"),   8.0f);
            glUniform1f(glGetUniformLocation(mat.shader,"u_ssrThickness"), 0.15f);
            glUniform1i(glGetUniformLocation(mat.shader,"ssrBuffer"),      TEX_UNIT_SSR);
            glUniform1i(glGetUniformLocation(mat.shader,"u_depthBuffer"),  TEX_UNIT_DEPTH);
            glUniform1i(glGetUniformLocation(mat.shader,"u_useVertexColor"), 0);

            if (mat.diffuseTex) {
                glActiveTexture(GL_TEXTURE0+TEX_UNIT_DIFFUSE);
                glBindTexture(GL_TEXTURE_2D,mat.diffuseTex);
                glUniform1i(glGetUniformLocation(mat.shader,"diffuseTexture"),TEX_UNIT_DIFFUSE);
                glUniform1i(glGetUniformLocation(mat.shader,"hasTexture"),1);
            } else { glUniform1i(glGetUniformLocation(mat.shader,"hasTexture"),0); }

            if (mat.normalTex) {
                glActiveTexture(GL_TEXTURE0+TEX_UNIT_NORMAL);
                glBindTexture(GL_TEXTURE_2D,mat.normalTex);
                glUniform1i(glGetUniformLocation(mat.shader,"normalMap"),    TEX_UNIT_NORMAL);
                glUniform1i(glGetUniformLocation(mat.shader,"hasNormalMap"), 1);
            } else { glUniform1i(glGetUniformLocation(mat.shader,"hasNormalMap"),0); }

            if (hasSky) {
                glUniform1i(glGetUniformLocation(mat.shader,"envMap"),    TEX_UNIT_ENV);
                glUniform1i(glGetUniformLocation(mat.shader,"hasEnvMap"), isHDRSky?1:0);
            } else { glUniform1i(glGetUniformLocation(mat.shader,"hasEnvMap"),0); }

            if (mat.roughMetTex) {
                glActiveTexture(GL_TEXTURE0+TEX_UNIT_ROUGH_MET);
                glBindTexture(GL_TEXTURE_2D,mat.roughMetTex);
                glUniform1i(glGetUniformLocation(mat.shader,"roughMetMap"),    TEX_UNIT_ROUGH_MET);
                glUniform1i(glGetUniformLocation(mat.shader,"hasRoughMetMap"), 1);
            } else { glUniform1i(glGetUniformLocation(mat.shader,"hasRoughMetMap"),0); }

            if (mat.emissiveTex) {
                glActiveTexture(GL_TEXTURE0+TEX_UNIT_EMISSIVE);
                glBindTexture(GL_TEXTURE_2D,mat.emissiveTex);
                glUniform1i(glGetUniformLocation(mat.shader,"emissiveMap"),    TEX_UNIT_EMISSIVE);
                glUniform1i(glGetUniformLocation(mat.shader,"hasEmissiveMap"), 1);
            } else { glUniform1i(glGetUniformLocation(mat.shader,"hasEmissiveMap"),0); }

            for (int si = 0; si < 4; si++) {
                char uname[32];
                snprintf(uname,32,"u_shadowMap[%d]",si);
                glUniform1i(glGetUniformLocation(mat.shader,uname), TEX_UNIT_SHADOW_BASE+si);
            }

            glBindVertexArray(m.VAO);
            if (m.useIndices)
                glDrawElements(GL_TRIANGLES, m.vertexCount, GL_UNSIGNED_INT, 0);
            else
                glDrawArrays(GL_TRIANGLES, 0, m.vertexCount);
        });

        if (hasSky) {
            glDepthFunc(GL_LEQUAL);
            glUseProgram(skyProg);
            glm::mat4 vSky = glm::mat4(glm::mat3(viewMat));
            glUniformMatrix4fv(glGetUniformLocation(skyProg,"view"),       1,GL_FALSE,glm::value_ptr(vSky));
            glUniformMatrix4fv(glGetUniformLocation(skyProg,"projection"), 1,GL_FALSE,glm::value_ptr(proj));
            glUniform1f(glGetUniformLocation(skyProg,"u_skyExposure"), 1.0f);
            glUniform3f(glGetUniformLocation(skyProg,"u_skyTint"),     1.0f,1.0f,1.0f);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D,skyTex);
            glUniform1i(glGetUniformLocation(skyProg,"skybox"),0);
            glBindVertexArray(renderer.skyVAO);
            glDrawArrays(GL_TRIANGLES,0,36);
            glDepthFunc(GL_LESS);
        }

        glBindFramebuffer(GL_READ_FRAMEBUFFER, mainFBO);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, ssrFBO[ssrPing]);
        glBlitFramebuffer(0,0,renderW,renderH,0,0,renderW,renderH,GL_COLOR_BUFFER_BIT,GL_LINEAR);

        glBindFramebuffer(GL_READ_FRAMEBUFFER, mainFBO);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
        glBlitFramebuffer(0,0,renderW,renderH,0,0,display_w,display_h,GL_COLOR_BUFFER_BIT,GL_LINEAR);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);

        ssrPing      = 1 - ssrPing;
        taaFrame++;
        prevProjView = proj * viewMat;

        DebugOverlay::Get().Render();
        glfwSwapBuffers(window);
    }

    audio.shutdown();
    lightingSystem.Shutdown();
    DebugOverlay::Get().Shutdown();
    sceneManager.cleanup();
    SceneManager::Cleanup(registry);
    glDeleteTextures(1,&mainColourTex);
    glDeleteTextures(1,&mainDepthTex);
    glDeleteFramebuffers(1,&mainFBO);
    glDeleteTextures(2,ssrTex);
    glDeleteFramebuffers(2,ssrFBO);
    glfwDestroyWindow(window);
    glfwTerminate();
    cout << "[GAME] Closed." << endl;
    return 0;
}