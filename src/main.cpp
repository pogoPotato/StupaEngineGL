//written by sleep driven raccoon at 5am in the morning --baby the journey begins 
//day 2 --- VCT i hate you <<-- new me js for contect its my version controll tool
//day3 -- alright i give up on writing these comments, its just gonna be a mess of random thoughts
//day 4 -- im drunk ag and i wil do this 


//day after more than 1.5 years -- i have a vulkan engine rn 
//fuck this opengl but guess what i learned my vulkan engine have soo many good stuff and guess what
//everything are polished

//NEW ME BEFORE OPEN SOURSING THIS
// to the reader if u are reading my code please dont jusge my slang 
//half of the engine is drunk written 


//update
//alright i know this file is spaghetti,  dont mix ai and human together -- speaking from experience
//also this code in mix of majority things like connection and rending setup aswell
#include <glad/glad.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <entt/entt.hpp>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <stb_image.h>

#include "renderer.h"
#include "components.h"
#include "shaders.h"
#include "resources.h"
#include "scenemanager.h"
#include "inputManager.h"
#include "modelloader.h"
#include "logger.h"
#include "scriptManager.h"
#include "scriptSystem.h"
#include "sceneserializer.h"
#include "gamebuilder.h"
#include "guizmoManager.h"
#include "AnimationSystem.h"
#include "LightingSystem.h"
#include "audioSystem.h"
#include <gusmo/ImGuizmo.h>
#include "DebugOverlay.h"


using namespace std;

float deltaTime = 0.0f, lastFrame = 0.0f;

static constexpr int TEX_UNIT_DIFFUSE     = 0;
static constexpr int TEX_UNIT_NORMAL      = 1;
static constexpr int TEX_UNIT_ENV         = 2;
static constexpr int TEX_UNIT_ROUGH_MET   = 3;
static constexpr int TEX_UNIT_EMISSIVE    = 4;
static constexpr int TEX_UNIT_SSR         = 5;
static constexpr int TEX_UNIT_SHADOW_BASE = 6;
static constexpr int TEX_UNIT_DEPTH       = 10;

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
    DebugOverlay::Get().SetScreenSize(width, height);
}

//u can make scripts from editor or just create ur own but from editor it gives a basicc structure to work onn
//also it doesnt have auto acctach make sure u regiister it here and then attach it to entity from editor or from code whatever u like
void RegisterAllScripts()
{
    auto& sm = ScriptManager::Instance();
    //usecase -- sm.RegisterScript<ScriptName>("ScriptName");
}

int main()
{
    LOG_INFO("App starting...");

    if (!glfwInit()) { LOG_ERROR("GLFW init failed!"); return -1; }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(1920, 1080, "STUPA_Engine v0.2.3", nullptr, nullptr);
    if (!window) { LOG_ERROR("Window creation failed!"); glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    gInput.setupCallbacks(window);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    { LOG_ERROR("GLAD init failed!"); return -1; }

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);
    LOG_SUCCESS("OpenGL ready");

    DebugOverlay::Get().Init(1920, 1080);

    auto& audio = STUPA::AudioSystem::getInstance();
    if (audio.init()) LOG_SUCCESS("AudioSystem ready");
    else              LOG_ERROR("AudioSystem init failed — continuing without audio");

    Renderer renderer;
    renderer.objProg        = createProgram(objVS,    objFS);
    unsigned int depthProg  = createProgram(depthVS,  depthFS);
    unsigned int skyProg    = createProgram(skyVS,    skyFS);
    unsigned int simpleProg = createProgram(simpleVS, simpleFS);
    renderer.createGeometry();
    LOG_SUCCESS("Shaders + geometry ready");

    renderer.viewportW = 1920; renderer.viewportH = 1080;
    renderer.viewportFBO = 0;  renderer.viewportTex = 0;
    unsigned int viewportRBO = 0;
    unsigned int viewportDepthTex = 0;

    unsigned int ssrFBO[2]  = {0, 0};
    unsigned int ssrTex[2]  = {0, 0};
    int          ssrPing    = 0;

    glm::mat4 prevProjectionView = glm::mat4(1.0f);

    auto createSSRFBO = [](unsigned int& fbo, unsigned int& tex, int w, int h) {
        if (fbo) { glDeleteFramebuffers(1, &fbo); glDeleteTextures(1, &tex); }
        glGenFramebuffers(1, &fbo);
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glGenTextures(1, &tex);
        glBindTexture(GL_TEXTURE_2D, tex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB16F, w, h, 0, GL_RGB, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    };

    auto resizeViewport = [&](int w, int h)
    {
        if (w < 1 || h < 1) return;
        renderer.viewportW = w; renderer.viewportH = h;

        if (renderer.viewportFBO) {
            glDeleteFramebuffers(1,  &renderer.viewportFBO);
            glDeleteTextures(1,      &renderer.viewportTex);
            glDeleteTextures(1,      &viewportDepthTex);
            glDeleteRenderbuffers(1, &viewportRBO);
        }

        glGenFramebuffers(1, &renderer.viewportFBO);
        glBindFramebuffer(GL_FRAMEBUFFER, renderer.viewportFBO);

        glGenTextures(1, &renderer.viewportTex);
        glBindTexture(GL_TEXTURE_2D, renderer.viewportTex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB16F, w, h, 0, GL_RGB, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                               GL_TEXTURE_2D, renderer.viewportTex, 0);

        glGenTextures(1, &viewportDepthTex);
        glBindTexture(GL_TEXTURE_2D, viewportDepthTex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT32F, w, h, 0,
                     GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                               GL_TEXTURE_2D, viewportDepthTex, 0);

        glBindFramebuffer(GL_FRAMEBUFFER, 0);

        createSSRFBO(ssrFBO[0], ssrTex[0], w, h);
        createSSRFBO(ssrFBO[1], ssrTex[1], w, h);
    };
    resizeViewport(renderer.viewportW, renderer.viewportH);

    entt::registry registry;
    SceneManager sceneManager;
    LightingSystem lightingSystem;
    lightingSystem.Init();
    sceneManager.init(&registry, &renderer.camera, &renderer);
    RegisterAllScripts();

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();

    io.ConfigWindowsMoveFromTitleBarOnly = true;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    ImGui::StyleColorsDark();
    ImGuiStyle& s = ImGui::GetStyle();
    s.WindowRounding    = 4.0f;
    s.FrameRounding     = 3.0f;
    s.TabRounding       = 3.0f;
    s.ScrollbarRounding = 3.0f;
    s.GrabRounding      = 3.0f;
    s.WindowBorderSize  = 1.0f;
    s.FrameBorderSize   = 0.0f;
    s.ItemSpacing       = ImVec2(6, 4);
    s.WindowPadding     = ImVec2(8, 8);
    s.FramePadding      = ImVec2(5, 3);
    s.ScrollbarSize     = 12.0f;
    s.GrabMinSize       = 10.0f;

    ImVec4* c = s.Colors;
    c[ImGuiCol_WindowBg]             = ImVec4(0.18f, 0.18f, 0.18f, 1.00f);
    c[ImGuiCol_ChildBg]              = ImVec4(0.15f, 0.15f, 0.15f, 1.00f);
    c[ImGuiCol_PopupBg]              = ImVec4(0.12f, 0.12f, 0.12f, 1.00f);
    c[ImGuiCol_TitleBg]              = ImVec4(0.10f, 0.10f, 0.10f, 1.00f);
    c[ImGuiCol_TitleBgActive]        = ImVec4(0.18f, 0.38f, 0.60f, 1.00f);
    c[ImGuiCol_TitleBgCollapsed]     = ImVec4(0.10f, 0.10f, 0.10f, 1.00f);
    c[ImGuiCol_FrameBg]              = ImVec4(0.12f, 0.12f, 0.12f, 1.00f);
    c[ImGuiCol_FrameBgHovered]       = ImVec4(0.22f, 0.22f, 0.22f, 1.00f);
    c[ImGuiCol_FrameBgActive]        = ImVec4(0.28f, 0.28f, 0.28f, 1.00f);
    c[ImGuiCol_Button]               = ImVec4(0.26f, 0.26f, 0.26f, 1.00f);
    c[ImGuiCol_ButtonHovered]        = ImVec4(0.35f, 0.35f, 0.35f, 1.00f);
    c[ImGuiCol_ButtonActive]         = ImVec4(0.18f, 0.44f, 0.74f, 1.00f);
    c[ImGuiCol_Header]               = ImVec4(0.18f, 0.38f, 0.60f, 0.45f);
    c[ImGuiCol_HeaderHovered]        = ImVec4(0.18f, 0.38f, 0.60f, 0.70f);
    c[ImGuiCol_HeaderActive]         = ImVec4(0.18f, 0.38f, 0.60f, 1.00f);
    c[ImGuiCol_Tab]                  = ImVec4(0.14f, 0.14f, 0.14f, 1.00f);
    c[ImGuiCol_TabHovered]           = ImVec4(0.28f, 0.28f, 0.28f, 1.00f);
    c[ImGuiCol_TabActive]            = ImVec4(0.18f, 0.38f, 0.60f, 1.00f);
    c[ImGuiCol_ScrollbarBg]          = ImVec4(0.10f, 0.10f, 0.10f, 1.00f);
    c[ImGuiCol_ScrollbarGrab]        = ImVec4(0.30f, 0.30f, 0.30f, 1.00f);
    c[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.40f, 0.40f, 0.40f, 1.00f);
    c[ImGuiCol_ScrollbarGrabActive]  = ImVec4(0.55f, 0.55f, 0.55f, 1.00f);
    c[ImGuiCol_Separator]            = ImVec4(0.30f, 0.30f, 0.30f, 1.00f);
    c[ImGuiCol_SeparatorHovered]     = ImVec4(0.20f, 0.50f, 0.90f, 0.80f);
    c[ImGuiCol_SeparatorActive]      = ImVec4(0.20f, 0.50f, 0.90f, 1.00f);
    c[ImGuiCol_ResizeGrip]           = ImVec4(0.26f, 0.59f, 0.98f, 0.20f);
    c[ImGuiCol_ResizeGripHovered]    = ImVec4(0.26f, 0.59f, 0.98f, 0.67f);
    c[ImGuiCol_ResizeGripActive]     = ImVec4(0.26f, 0.59f, 0.98f, 0.95f);
    c[ImGuiCol_CheckMark]            = ImVec4(0.26f, 0.70f, 0.98f, 1.00f);
    c[ImGuiCol_SliderGrab]           = ImVec4(0.26f, 0.59f, 0.98f, 0.78f);
    c[ImGuiCol_SliderGrabActive]     = ImVec4(0.46f, 0.54f, 0.80f, 0.60f);
    c[ImGuiCol_Text]                 = ImVec4(0.90f, 0.90f, 0.90f, 1.00f);
    c[ImGuiCol_TextDisabled]         = ImVec4(0.50f, 0.50f, 0.50f, 1.00f);
    c[ImGuiCol_MenuBarBg]            = ImVec4(0.12f, 0.12f, 0.12f, 1.00f);

    if (!ImGui_ImplGlfw_InitForOpenGL(window, true))
    { LOG_ERROR("ImGui GLFW init failed!"); return -1; }
    if (!ImGui_ImplOpenGL3_Init("#version 330"))
    { LOG_ERROR("ImGui OpenGL init failed!"); return -1; }

    static char texPath[128]  = "Assets/diffuse.jpg";
    static char normPath[128] = "Assets/normal.jpg";

    unsigned int skyTex = 0;
    bool hasSky = false, isHDRSky = false;
   

    //for windows uncomment the following code snippet for linux yeah i dont have that auto skybox loading yet so if u want
    //just load with absolute path in linux way
    /*
    vector<string> skyPaths = {
        "../Assets/Sky_Box/sky.hdr",         "../Assets/Sky_Box/sky.exr",
        "../Assets/Sky_Box/skybox.hdr",      "../Assets/Sky_Box/skybox.exr",
        "../Assets/Sky_Box/environment.hdr", "../Assets/Sky_Box/environment.exr",
        "../Assets/Sky_Box/sky.jpg",         "../Assets/Sky_Box/sky.png"
    };*/
    glGenTextures(1, &skyTex);
    glBindTexture(GL_TEXTURE_2D, skyTex);
    int w, h, n;
    for (const auto& path : skyPaths) {
        stbi_set_flip_vertically_on_load(false);
        if (float* d = stbi_loadf(path.c_str(), &w, &h, &n, 0)) {
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGB16F,w,h,0,GL_RGB,GL_FLOAT,d);
            stbi_image_free(d); hasSky=true; isHDRSky=true;
            LOG_SUCCESS("HDR skybox: "+path); break;
        }
        if (unsigned char* d = stbi_load(path.c_str(), &w, &h, &n, 0)) {
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,w,h,0,GL_RGB,GL_UNSIGNED_BYTE,d);
            stbi_image_free(d); hasSky=true; isHDRSky=false;
            LOG_SUCCESS("LDR skybox: "+path); break;
        }
    }
    stbi_set_flip_vertically_on_load(false);
    if (hasSky) {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glGenerateMipmap(GL_TEXTURE_2D);
    }

    const float LEFT_W   = 280.0f;
    const float RIGHT_W  = 320.0f;
    const float BOTTOM_H = 220.0f;

   //main loop -- this is where all the magic happens, from input handling to scene updates and rendering
    while (!glfwWindowShouldClose(window))
    {
        float cf = (float)glfwGetTime();
        deltaTime = cf - lastFrame;
        lastFrame = cf;
        glfwPollEvents();
        gInput.update();

        audio.setListenerPosition(renderer.camera.pos.x,
                                  renderer.camera.pos.y,
                                  renderer.camera.pos.z);
        audio.setListenerDirection(renderer.camera.front.x,
                                   renderer.camera.front.y,
                                   renderer.camera.front.z);
        audio.update();

        {
            static bool f3Last = false;
            bool f3Now = glfwGetKey(window, GLFW_KEY_F3) == GLFW_PRESS;
            if (f3Now && !f3Last) {
                auto& dbg = DebugOverlay::Get();
                bool next = !dbg.showHUD;
                dbg.showHUD = dbg.showLines = dbg.showBoxes =
                dbg.showLabels = dbg.showEntityInfo = next;
            }
            f3Last = f3Now;
        }

        
        sceneManager.handleCameraInput(window, deltaTime);
        
        sceneManager.handleSceneLogic(deltaTime);
        ScriptSystem::Update(registry, deltaTime, sceneManager.isPlayMode);
        lightingSystem.Update(registry);
        AnimationSystem::Update(registry, deltaTime);

        float aspect = (float)renderer.viewportW /
                       (float)(renderer.viewportH < 1 ? 1 : renderer.viewportH);
        glm::mat4 proj = glm::perspective(glm::radians(renderer.camera.fov),
                                          aspect, 0.1f, 100.0f);
        glm::mat4 view = glm::lookAt(renderer.camera.pos,
                                     renderer.camera.pos + renderer.camera.front,
                                     renderer.camera.up);

        if (sceneManager.isPlayMode)
            DebugOverlay::Get().BeginFrame(deltaTime, view, proj);

        if (sceneManager.guizmoManager)
            sceneManager.guizmoManager->SetViewProjection(view, proj);

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
        ImGuizmo::BeginFrame();

        const float SW = io.DisplaySize.x;
        const float SH = io.DisplaySize.y;

        sceneManager.layoutToolbarH = 0.0f;
        sceneManager.layoutLeftW    = LEFT_W;
        sceneManager.layoutRightW   = RIGHT_W;
        sceneManager.layoutBottomH  = BOTTOM_H;
        sceneManager.layoutSW       = SW;
        sceneManager.layoutSH       = SH;

        sceneManager.handleImGui(window, texPath, normPath);

        lightingSystem.RenderShadowPasses(registry, depthProg);

        int ssrRead  = 1 - ssrPing;

        glBindFramebuffer(GL_FRAMEBUFFER, renderer.viewportFBO);
        glViewport(0, 0, renderer.viewportW, renderer.viewportH);
        glClearColor(0.1f, 0.1f, 0.1f, 1.f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(simpleProg);
        glUniformMatrix4fv(glGetUniformLocation(simpleProg,"view"),       1,GL_FALSE,glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(simpleProg,"projection"), 1,GL_FALSE,glm::value_ptr(proj));
        glUniformMatrix4fv(glGetUniformLocation(simpleProg,"model"),      1,GL_FALSE,glm::value_ptr(glm::mat4(1)));
        glUniform3f(glGetUniformLocation(simpleProg,"color"), 0.5f, 0.5f, 0.5f);
        glUniform1f(glGetUniformLocation(simpleProg,"alpha"), 1.0f);
        glBindVertexArray(renderer.gridVAO);
        glDrawArrays(GL_LINES, 0, 164);

        glDisable(GL_CULL_FACE);

        if (hasSky) {
            glActiveTexture(GL_TEXTURE0 + TEX_UNIT_ENV);
            glBindTexture(GL_TEXTURE_2D, skyTex);
        }

        glActiveTexture(GL_TEXTURE0 + TEX_UNIT_DEPTH);
        glBindTexture(GL_TEXTURE_2D, viewportDepthTex);

        glActiveTexture(GL_TEXTURE0 + TEX_UNIT_SSR);
        glBindTexture(GL_TEXTURE_2D, ssrTex[ssrRead]);

        lightingSystem.BindLightsToShader(renderer.objProg);
        GLuint lastBoundShader = renderer.objProg;


        registry.view<Transform, Mesh, Material>().each([&](entt::entity entity, Transform& t, Mesh& m, Material& mat)
        {
            if (mat.shader != lastBoundShader) {
                glUseProgram(mat.shader);
                lightingSystem.BindLightsToShader(mat.shader);
                lastBoundShader = mat.shader;
                if (hasSky)
                    glUniform1i(glGetUniformLocation(mat.shader,"envMap"), TEX_UNIT_ENV);
            } else {
                glUseProgram(mat.shader);
            }

            glUniform3fv(glGetUniformLocation(mat.shader,"viewPos"),
                         1, glm::value_ptr(renderer.camera.pos));
            glUniform3fv(glGetUniformLocation(mat.shader,"objectColor"),
                         1, glm::value_ptr(mat.color));
            glUniformMatrix4fv(glGetUniformLocation(mat.shader,"model"),
                               1, GL_FALSE, glm::value_ptr(t.getMatrix()));
            glUniformMatrix4fv(glGetUniformLocation(mat.shader,"view"),
                               1, GL_FALSE, glm::value_ptr(view));
            glUniformMatrix4fv(glGetUniformLocation(mat.shader,"projection"),
                               1, GL_FALSE, glm::value_ptr(proj));

            glUniform1f(glGetUniformLocation(mat.shader,"roughness"), mat.roughness);
            glUniform1f(glGetUniformLocation(mat.shader,"metalness"), mat.metalness);
            glUniform1f(glGetUniformLocation(mat.shader,"emissive"),  mat.emissive);
            glUniform1f(glGetUniformLocation(mat.shader,"u_ao"),      1.0f);

            glUniform1f(glGetUniformLocation(mat.shader,"u_fogDensity"),       0.0f);
            glUniform1f(glGetUniformLocation(mat.shader,"u_fogHeightFalloff"), 0.3f);
            glUniform3f(glGetUniformLocation(mat.shader,"u_fogColor"),         0.5f, 0.6f, 0.7f);
            glUniform1f(glGetUniformLocation(mat.shader,"u_rimStrength"),      0.0f);
            glUniform3f(glGetUniformLocation(mat.shader,"u_rimColor"),         1.0f, 1.0f, 1.0f);
            glUniform1f(glGetUniformLocation(mat.shader,"u_vignetteStrength"), 0.0f);

            bool matHasSSR = (mat.roughness < 0.75f);
            glUniform1i(glGetUniformLocation(mat.shader,"hasSSR"),
                        matHasSSR ? 1 : 0);
            glUniform1f(glGetUniformLocation(mat.shader,"u_ssrStrength"),
                        matHasSSR ? 1.0f : 0.0f);
            glUniform1f(glGetUniformLocation(mat.shader,"u_ssrStep"),      0.1f);
            glUniform1f(glGetUniformLocation(mat.shader,"u_ssrMaxDist"),   8.0f);
            glUniform1f(glGetUniformLocation(mat.shader,"u_ssrThickness"), 0.15f);
            glUniform1i(glGetUniformLocation(mat.shader,"ssrBuffer"),      TEX_UNIT_SSR);
            glUniform1i(glGetUniformLocation(mat.shader,"u_depthBuffer"),  TEX_UNIT_DEPTH);
            glUniform1i(glGetUniformLocation(mat.shader,"u_useVertexColor"), 0);

            glUniformMatrix4fv(glGetUniformLocation(mat.shader,"u_prevMVP"),
                               1, GL_FALSE, glm::value_ptr(prevProjectionView));

            if (mat.diffuseTex) {
                glActiveTexture(GL_TEXTURE0 + TEX_UNIT_DIFFUSE);
                glBindTexture(GL_TEXTURE_2D, mat.diffuseTex);
                glUniform1i(glGetUniformLocation(mat.shader,"diffuseTexture"), TEX_UNIT_DIFFUSE);
                glUniform1i(glGetUniformLocation(mat.shader,"hasTexture"), 1);
            } else {
                glUniform1i(glGetUniformLocation(mat.shader,"hasTexture"), 0);
            }

            if (mat.normalTex) {
                glActiveTexture(GL_TEXTURE0 + TEX_UNIT_NORMAL);
                glBindTexture(GL_TEXTURE_2D, mat.normalTex);
                glUniform1i(glGetUniformLocation(mat.shader,"normalMap"),    TEX_UNIT_NORMAL);
                glUniform1i(glGetUniformLocation(mat.shader,"hasNormalMap"), 1);
            } else {
                glUniform1i(glGetUniformLocation(mat.shader,"hasNormalMap"), 0);
            }

            if (hasSky) {
                glUniform1i(glGetUniformLocation(mat.shader,"envMap"),    TEX_UNIT_ENV);
                glUniform1i(glGetUniformLocation(mat.shader,"hasEnvMap"), isHDRSky ? 1 : 0);
            } else {
                glUniform1i(glGetUniformLocation(mat.shader,"hasEnvMap"), 0);
            }

            if (mat.roughMetTex) {
                glActiveTexture(GL_TEXTURE0 + TEX_UNIT_ROUGH_MET);
                glBindTexture(GL_TEXTURE_2D, mat.roughMetTex);
                glUniform1i(glGetUniformLocation(mat.shader,"roughMetMap"),    TEX_UNIT_ROUGH_MET);
                glUniform1i(glGetUniformLocation(mat.shader,"hasRoughMetMap"), 1);
            } else {
                glUniform1i(glGetUniformLocation(mat.shader,"hasRoughMetMap"), 0);
            }

            if (mat.emissiveTex) {
                glActiveTexture(GL_TEXTURE0 + TEX_UNIT_EMISSIVE);
                glBindTexture(GL_TEXTURE_2D, mat.emissiveTex);
                glUniform1i(glGetUniformLocation(mat.shader,"emissiveMap"),    TEX_UNIT_EMISSIVE);
                glUniform1i(glGetUniformLocation(mat.shader,"hasEmissiveMap"), 1);
            } else {
                glUniform1i(glGetUniformLocation(mat.shader,"hasEmissiveMap"), 0);
            }

            for (int si = 0; si < 4; si++) {
                char uname[32];
                snprintf(uname, 32, "u_shadowMap[%d]", si);
                glUniform1i(glGetUniformLocation(mat.shader, uname),
                            TEX_UNIT_SHADOW_BASE + si);
            }

            // Upload bone palette if this entity has an Animator with bones.
            // The shader uses uHasBones to decide whether to apply skinning.
            {
                bool hasBones = false;
                if (registry.all_of<Animator>(entity))
                {
                    auto& anim = registry.get<Animator>(entity);
                    int boneCount = (int)std::min((int)anim.boneTransforms.size(), 100);
                    if (boneCount > 0)
                    {
                        hasBones = true;
                        glUniformMatrix4fv(
                            glGetUniformLocation(mat.shader, "uBones"),
                            boneCount, GL_FALSE,
                            glm::value_ptr(anim.boneTransforms[0]));
                    }
                }
                glUniform1i(glGetUniformLocation(mat.shader, "uHasBones"), hasBones ? 1 : 0);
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
            glm::mat4 vSky = glm::mat4(glm::mat3(view));
            glUniformMatrix4fv(glGetUniformLocation(skyProg,"view"),
                               1, GL_FALSE, glm::value_ptr(vSky));
            glUniformMatrix4fv(glGetUniformLocation(skyProg,"projection"),
                               1, GL_FALSE, glm::value_ptr(proj));
            glUniform1f(glGetUniformLocation(skyProg,"u_skyExposure"), 1.0f);
            glUniform3f(glGetUniformLocation(skyProg,"u_skyTint"), 1.0f, 1.0f, 1.0f);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, skyTex);
            glUniform1i(glGetUniformLocation(skyProg,"skybox"), 0);
            glBindVertexArray(renderer.skyVAO);
            glDrawArrays(GL_TRIANGLES, 0, 36);
            glDepthFunc(GL_LESS);
        }

        glBindFramebuffer(GL_READ_FRAMEBUFFER, renderer.viewportFBO);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, ssrFBO[ssrPing]);
        glBlitFramebuffer(0, 0, renderer.viewportW, renderer.viewportH,
                          0, 0, renderer.viewportW, renderer.viewportH,
                          GL_COLOR_BUFFER_BIT, GL_LINEAR);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);

        ssrPing        = 1 - ssrPing;
        prevProjectionView = proj * view;

        if (sceneManager.isPlayMode)
            DebugOverlay::Get().Render();

        glBindFramebuffer(GL_FRAMEBUFFER, 0);

        ImGui::Render();
        int dw, dh;
        glfwGetFramebufferSize(window, &dw, &dh);
        glViewport(0, 0, dw, dh);
        glClearColor(0.08f, 0.08f, 0.08f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
    }

    audio.shutdown();
    sceneManager.cleanup();
    SceneManager::Cleanup(registry);
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glDeleteTextures(1, &viewportDepthTex);
    glDeleteTextures(2, ssrTex);
    glDeleteFramebuffers(2, ssrFBO);
    glfwDestroyWindow(window);
    DebugOverlay::Get().Shutdown();
    glfwTerminate();
    return 0;
}