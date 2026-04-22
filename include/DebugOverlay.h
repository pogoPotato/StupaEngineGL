#pragma once

// this file was custom dont relay on this for anything, its just a debug overlay that draws lines, boxes 
//and text in the world for debugging purposes. it is used by the editor and can be used by game code as well,
// but is not required for anything. it is also compiled out of the game build, so it has no performance impact on the final game.
// it is a singleton class that can be accessed from anywhere in the code.

#include <string>
#include <vector>
#include <glm/glm.hpp>

// ---- Primitive structs (unchanged, kept for ABI compatibility) ----
struct DebugLine {
    glm::vec3 start, end, color;
    float duration;
};
struct DebugBox {
    glm::vec3 center, extents, color;
    float duration;
};
struct DebugLabel {
    glm::vec3   worldPos;
    std::string text;
    glm::vec3   color;
    float       duration;
};

#ifdef STUPA_GAME_BUILD
//empty stub implementation for game build — all calls compile but do nothing, and flags still exist so code that reads them compiles
class DebugOverlay {
public:
    static DebugOverlay& Get() { static DebugOverlay i; return i; }
    void Init(int,int){}
    void Shutdown(){}
    void BeginFrame(float, const glm::mat4&, const glm::mat4&){}
    void Render(){}
    void SetScreenSize(int,int){}
    void AddLine(glm::vec3,glm::vec3,glm::vec3={0,1,0},float=0.f){}
    void AddRaycast(glm::vec3,glm::vec3,bool){}
    void AddVelocity(glm::vec3,glm::vec3){}
    void AddPathLine(glm::vec3,glm::vec3){}
    void AddAABB(glm::vec3,glm::vec3,glm::vec3={1,1,0},float=0.f){}
    void AddLabel(glm::vec3,const std::string&,glm::vec3={1,1,1},float=0.f){}
    // Collider / velocity helpers (new)
    void AddColliderBox(glm::vec3,glm::vec3,glm::vec3,bool=false,float=0.f){}
    void AddVelocityVector(glm::vec3,glm::vec3,float=1.f){}
    // Flags — still exist so code that reads them compiles
    bool showHUD          = false;
    bool showLines        = false;
    bool showBoxes        = false;
    bool showLabels       = false;
    bool showEntityInfo   = false;
    bool showDebugOverlay = false;
    bool isEditorPlayMode = false;
    std::string gpuOverride;
private:
    DebugOverlay() = default;
};

#else  // editor build — full implementation

class DebugOverlay {
public:
    //singleton access
    static DebugOverlay& Get();

    // lifecycle
    void Init(int screenW, int screenH);
    void Shutdown();

    //perframe update and render shit
    void BeginFrame(float deltaTime,
                    const glm::mat4& view,
                    const glm::mat4& projection);
    void Render();

    // resize callback from editor when screen size changes
    void SetScreenSize(int w, int h);

   //primitives

    // Generic line (world space, optional duration)
    void AddLine(glm::vec3 from, glm::vec3 to,
                 glm::vec3 color = {0,1,0}, float duration = 0.f);

    //convenience
    void AddRaycast (glm::vec3 from, glm::vec3 to, bool hit);
    void AddVelocity(glm::vec3 origin, glm::vec3 velocity);
    void AddPathLine(glm::vec3 from, glm::vec3 to);

    // AABB box
    void AddAABB(glm::vec3 center, glm::vec3 extents,
                 glm::vec3 color = {1,1,0}, float duration = 0.f);

    // World-space text label
    void AddLabel(glm::vec3 worldPos, const std::string& text,
                  glm::vec3 color = {1,1,1}, float duration = 0.f);

  //some random shit writtn by ai

    // Draws a collider AABB.
    //   isTrigger = changes colour (yellow vs cyan)
    void AddColliderBox(glm::vec3 worldPos, glm::vec3 extents,
                        glm::vec3 offset,
                        bool isTrigger = false,
                        float duration = 0.f);

    // Draws a velocity arrow from origin.
    //   scale multiplies the arrow length (use 1.f normally)
    void AddVelocityVector(glm::vec3 origin, glm::vec3 velocity,
                           float scale = 1.f);

    //display toggle
    bool showHUD          = true;
    bool showLines        = true;
    bool showBoxes        = true;
    bool showLabels       = false;   
    bool showEntityInfo   = true;    
    bool showDebugOverlay = false;   
    bool isEditorPlayMode = false;  

    std::string gpuOverride;         // override GL_RENDERER string

private:
    DebugOverlay() = default;

    // internal pass
    void RenderHUDBar();
    void RenderLines();
    void RenderBoxes();
    void RenderLabels();            // world-space projected labels
    void RenderEntityInfoColumn();

    void DrawText2D(float x, float y, const std::string& text,
                    glm::vec3 color, float scale = 1.f);
    void DrawFilledRect(float x, float y, float w, float h,
                        glm::vec4 color);

    // Returns false if point is behind camera
    bool WorldToScreen(glm::vec3 world, glm::vec2& screen);


    unsigned int m_lineVAO = 0, m_lineVBO = 0;
    unsigned int m_quadVAO = 0, m_quadVBO = 0;
    unsigned int m_lineShader = 0;
    unsigned int m_quadShader = 0;
    unsigned int m_textShader = 0;
    unsigned int m_fontTex    = 0;
    unsigned int m_textVAO    = 0;
    unsigned int m_textVBO    = 0;

    int       m_screenW = 1280, m_screenH = 720;
    float     m_deltaTime = 0.f;
    float     m_fpsSmooth = 0.f;
    glm::mat4 m_view{1}, m_proj{1};

    std::vector<DebugLine>  m_lines;
    std::vector<DebugBox>   m_boxes;
    std::vector<DebugLabel> m_labels;

    struct EntityEntry { std::string text; glm::vec3 color; };
    std::vector<EntityEntry> m_entityColumn;


    unsigned int CompileShader(const char* vert, const char* frag);
    void BuildBitmapFont();
    void BuildQuadBuffers();
    void BuildLineBuffers();
};

#endif //Game build stub vs editor build