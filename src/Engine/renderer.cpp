// renderer.cpp - where the magic happens. or doesn't. depends on your shaders.
#include "renderer.h"
#include <iostream>
#include <vector>
#include <entt/entt.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "components.h"

unsigned int Renderer::createProgram(const char* vertexSrc, const char* fragmentSrc) {
    unsigned int vs = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vs, 1, &vertexSrc, nullptr);
    glCompileShader(vs);
    int success;
    char infoLog[512];
    glGetShaderiv(vs, GL_COMPILE_STATUS, &success);
    if(!success) { glGetShaderInfoLog(vs, 512, nullptr, infoLog); std::cout << "VS Error:\n" << infoLog << std::endl; }

    unsigned int fs = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fs, 1, &fragmentSrc, nullptr);
    glCompileShader(fs);
    glGetShaderiv(fs, GL_COMPILE_STATUS, &success);
    if(!success) { glGetShaderInfoLog(fs, 512, nullptr, infoLog); std::cout << "FS Error:\n" << infoLog << std::endl; }

    unsigned int prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);
    glLinkProgram(prog);
    glGetProgramiv(prog, GL_LINK_STATUS, &success);
    if(!success) { glGetProgramInfoLog(prog, 512, nullptr, infoLog); std::cout << "Program Error:\n" << infoLog << std::endl; }

    glDeleteShader(vs);
    glDeleteShader(fs);
    return prog;
}

void Renderer::createGeometry() {
    // Cube - old way without indices. whatever.
    float cubeVerts[] = {
        // pos                  // normal           // uv           // tangent
        -0.5f,-0.5f,-0.5f, 0,0,-1, 0,0, -1,0,0,  0.5f,-0.5f,-0.5f, 0,0,-1, 1,0, -1,0,0,  0.5f, 0.5f,-0.5f, 0,0,-1, 1,1, -1,0,0,
        0.5f, 0.5f,-0.5f, 0,0,-1, 1,1, -1,0,0,  -0.5f, 0.5f,-0.5f, 0,0,-1, 0,1, -1,0,0,  -0.5f,-0.5f,-0.5f, 0,0,-1, 0,0, -1,0,0,

        -0.5f,-0.5f, 0.5f, 0,0,1, 0,0, 1,0,0,   0.5f,-0.5f, 0.5f, 0,0,1, 1,0, 1,0,0,   0.5f, 0.5f, 0.5f, 0,0,1, 1,1, 1,0,0,
        0.5f, 0.5f, 0.5f, 0,0,1, 1,1, 1,0,0,   -0.5f, 0.5f, 0.5f, 0,0,1, 0,1, 1,0,0,   -0.5f,-0.5f, 0.5f, 0,0,1, 0,0, 1,0,0,

        -0.5f, 0.5f, 0.5f, -1,0,0, 1,0, 0,0,1, -0.5f, 0.5f,-0.5f, -1,0,0, 1,1, 0,0,1, -0.5f,-0.5f,-0.5f, -1,0,0, 0,1, 0,0,1,
        -0.5f,-0.5f,-0.5f, -1,0,0, 0,1, 0,0,1, -0.5f,-0.5f, 0.5f, -1,0,0, 0,0, 0,0,1, -0.5f, 0.5f, 0.5f, -1,0,0, 1,0, 0,0,1,

        0.5f, 0.5f, 0.5f, 1,0,0, 1,0, 0,0,-1,  0.5f, 0.5f,-0.5f, 1,0,0, 1,1, 0,0,-1,  0.5f,-0.5f,-0.5f, 1,0,0, 0,1, 0,0,-1,
        0.5f,-0.5f,-0.5f, 1,0,0, 0,1, 0,0,-1,  0.5f,-0.5f, 0.5f, 1,0,0, 0,0, 0,0,-1,  0.5f, 0.5f, 0.5f, 1,0,0, 1,0, 0,0,-1,

        -0.5f,-0.5f,-0.5f, 0,-1,0, 0,1, 1,0,0,  0.5f,-0.5f,-0.5f, 0,-1,0, 1,1, 1,0,0,  0.5f,-0.5f, 0.5f, 0,-1,0, 1,0, 1,0,0,
        0.5f,-0.5f, 0.5f, 0,-1,0, 1,0, 1,0,0,  -0.5f,-0.5f, 0.5f, 0,-1,0, 0,0, 1,0,0,  -0.5f,-0.5f,-0.5f, 0,-1,0, 0,1, 1,0,0,

        -0.5f, 0.5f,-0.5f, 0,1,0, 0,1, 1,0,0,   0.5f, 0.5f,-0.5f, 0,1,0, 1,1, 1,0,0,   0.5f, 0.5f, 0.5f, 0,1,0, 1,0, 1,0,0,
        0.5f, 0.5f, 0.5f, 0,1,0, 1,0, 1,0,0,   -0.5f, 0.5f, 0.5f, 0,1,0, 0,0, 1,0,0,   -0.5f, 0.5f,-0.5f, 0,1,0, 0,1, 1,0,0
    };

    glGenVertexArrays(1, &cubeVAO);
    glGenBuffers(1, &cubeVBO);
    glBindVertexArray(cubeVAO);
    glBindBuffer(GL_ARRAY_BUFFER, cubeVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(cubeVerts), cubeVerts, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 11 * sizeof(float), (void*)0); 
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 11 * sizeof(float), (void*)(3 * sizeof(float))); 
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 11 * sizeof(float), (void*)(6 * sizeof(float))); 
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, 11 * sizeof(float), (void*)(8 * sizeof(float))); 
    glEnableVertexAttribArray(3);

    // Plane - old way. same story.
    float planeVerts[] = {
        -0.5f,0,0.5f, 0,1,0, 0,1, 1,0,0,
        -0.5f,0,-0.5f,0,1,0, 0,0, 1,0,0,
        0.5f,0,-0.5f,0,1,0, 1,0, 1,0,0,
        0.5f,0,-0.5f,0,1,0, 1,0, 1,0,0,
        0.5f,0,0.5f,0,1,0, 1,1, 1,0,0,
        -0.5f,0,0.5f,0,1,0, 0,1, 1,0,0
    };
    
    glGenVertexArrays(1, &planeVAO); 
    glGenBuffers(1, &planeVBO);
    glBindVertexArray(planeVAO); 
    glBindBuffer(GL_ARRAY_BUFFER, planeVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(planeVerts), planeVerts, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 11 * sizeof(float), (void*)0); 
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 11 * sizeof(float), (void*)(3 * sizeof(float))); 
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 11 * sizeof(float), (void*)(6 * sizeof(float))); 
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, 11 * sizeof(float), (void*)(8 * sizeof(float))); 
    glEnableVertexAttribArray(3);

    // Grid - just lines. nothing fancy here.
    std::vector<float> gridLines;
    for(int i=-20;i<=20;i++){
        gridLines.push_back((float)i); gridLines.push_back(0); gridLines.push_back(-20);
        gridLines.push_back((float)i); gridLines.push_back(0); gridLines.push_back(20);
        gridLines.push_back(-20); gridLines.push_back(0); gridLines.push_back((float)i);
        gridLines.push_back(20); gridLines.push_back(0); gridLines.push_back((float)i);
    }
    glGenVertexArrays(1, &gridVAO); 
    glGenBuffers(1, &gridVBO);
    glBindVertexArray(gridVAO); 
    glBindBuffer(GL_ARRAY_BUFFER, gridVBO);
    glBufferData(GL_ARRAY_BUFFER, gridLines.size() * sizeof(float), gridLines.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0); 
    glEnableVertexAttribArray(0);

    // Skybox - just a big box around the scene
    float skyVerts[] = {
        -1,1,-1, -1,-1,-1, 1,-1,-1, 1,-1,-1, 1,1,-1, -1,1,-1,
        -1,-1,1, -1,-1,-1, -1,1,-1, -1,1,-1, -1,1,1, -1,-1,1,
        1,-1,-1, 1,-1,1, 1,1,1, 1,1,1, 1,1,-1, 1,-1,-1,
        -1,-1,1, -1,1,1, 1,1,1, 1,1,1, 1,-1,1, -1,-1,1,
        -1,1,-1, 1,1,-1, 1,1,1, 1,1,1, -1,1,1, -1,1,-1,
        -1,-1,-1, -1,-1,1, 1,-1,-1, 1,-1,-1, -1,-1,1, 1,-1,1
    };
    glGenVertexArrays(1, &skyVAO); 
    glGenBuffers(1, &skyVBO);
    glBindVertexArray(skyVAO); 
    glBindBuffer(GL_ARRAY_BUFFER, skyVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(skyVerts), skyVerts, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0); 
    glEnableVertexAttribArray(0);
}

void Renderer::createCameraPreview(int w, int h) {
    cameraPreviewW = w;
    cameraPreviewH = h;
    
    // cleanup the old one if it exists
    if(cameraPreviewFBO) {
        glDeleteFramebuffers(1, &cameraPreviewFBO);
        glDeleteTextures(1, &cameraPreviewTex);
        glDeleteRenderbuffers(1, &cameraPreviewRBO);
    }
    
    // create the framebuffer
    glGenFramebuffers(1, &cameraPreviewFBO);
    glBindFramebuffer(GL_FRAMEBUFFER, cameraPreviewFBO);
    
    // create the texture
    glGenTextures(1, &cameraPreviewTex);
    glBindTexture(GL_TEXTURE_2D, cameraPreviewTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, cameraPreviewTex, 0);
    
    // create the renderbuffer for depth
    glGenRenderbuffers(1, &cameraPreviewRBO);
    glBindRenderbuffer(GL_RENDERBUFFER, cameraPreviewRBO);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, w, h);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, cameraPreviewRBO);
    
    // check if it's complete or we're gonna have a bad time
    if(glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        printf("[ERROR] Camera preview framebuffer incomplete!\n");
    }
    
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Renderer::renderCameraPreview(entt::registry* registry, entt::entity camEntity) {
    if(!registry->valid(camEntity)) return;
    if(!registry->all_of<Transform, CameraComponent>(camEntity)) return;
    
    auto& camTrans = registry->get<Transform>(camEntity);
    auto& camComp = registry->get<CameraComponent>(camEntity);
    
    // create framebuffer if needed
    if(cameraPreviewFBO == 0) {
        createCameraPreview(512, 512);
    }
    
    // bind the preview framebuffer
    glBindFramebuffer(GL_FRAMEBUFFER, cameraPreviewFBO);
    glViewport(0, 0, cameraPreviewW, cameraPreviewH);
    glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    // setup camera matrices
    float aspect = (float)cameraPreviewW / (float)cameraPreviewH;
    glm::mat4 projection = glm::perspective(
        glm::radians(camComp.fov),
        aspect,
        camComp.nearPlane,
        camComp.farPlane
    );
    
    // Calculate camera front from rotation
    glm::vec3 camFront = glm::normalize(camTrans.rot * glm::vec3(0, 0, -1));
    glm::vec3 camUp = glm::normalize(camTrans.rot * glm::vec3(0, 1, 0));
    
    glm::mat4 view = glm::lookAt(
        camTrans.pos,
        camTrans.pos + camFront,
        camUp
    );
    
    // Render scene from this camera
    renderSceneFromCamera(registry, view, projection);
    
    // Restore default framebuffer
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Renderer::renderSceneFromCamera(entt::registry* registry, const glm::mat4& view, const glm::mat4& projection) {
    // Render skybox
    if(skyboxCubemap) {
        glDepthFunc(GL_LEQUAL);
        glUseProgram(skyProg);
        
        glm::mat4 skyView = glm::mat4(glm::mat3(view)); // Remove translation
        glUniformMatrix4fv(glGetUniformLocation(skyProg, "view"), 1, GL_FALSE, glm::value_ptr(skyView));
        glUniformMatrix4fv(glGetUniformLocation(skyProg, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
        
        glBindVertexArray(cubeVAO);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_CUBE_MAP, skyboxCubemap);
        glDrawArrays(GL_TRIANGLES, 0, 36);
        
        glDepthFunc(GL_LESS);
    }
    
    // Render all entities
    glUseProgram(objProg);
    glUniformMatrix4fv(glGetUniformLocation(objProg, "view"), 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(objProg, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
    
    // Light uniforms (you may need to adjust these)
    glUniform3f(glGetUniformLocation(objProg, "lightPos"), 5.0f, 10.0f, 5.0f);
    glUniform3f(glGetUniformLocation(objProg, "lightColor"), 1.0f, 1.0f, 1.0f);
    
    auto view_entities = registry->view<Transform, Mesh, Material>();
    for(auto e : view_entities) {
        auto& t = view_entities.get<Transform>(e);
        auto& mesh = view_entities.get<Mesh>(e);
        auto& mat = view_entities.get<Material>(e);
        
        // Model matrix
        glm::mat4 model = glm::mat4(1.0f);
        model = glm::translate(model, t.pos);
        model = model * glm::mat4_cast(t.rot);
        model = glm::scale(model, t.scale);
        
        glUniformMatrix4fv(glGetUniformLocation(objProg, "model"), 1, GL_FALSE, glm::value_ptr(model));
        glUniform3fv(glGetUniformLocation(objProg, "objectColor"), 1, glm::value_ptr(mat.color));
        // PBR Properties
        glUniform1f(glGetUniformLocation(objProg, "roughness"), mat.roughness);
        glUniform1f(glGetUniformLocation(objProg, "metalness"), mat.metalness);
        glUniform1f(glGetUniformLocation(objProg, "emissive"), mat.emissive);
        
        // Bind textures
        if(mat.diffuseTex) {
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, mat.diffuseTex);
            glUniform1i(glGetUniformLocation(objProg, "diffuseMap"), 0);
            glUniform1i(glGetUniformLocation(objProg, "hasDiffuseMap"), 1);
        } else {
            glUniform1i(glGetUniformLocation(objProg, "hasDiffuseMap"), 0);
        }
        
        if(mat.normalTex) {
            glActiveTexture(GL_TEXTURE1);
            glBindTexture(GL_TEXTURE_2D, mat.normalTex);
            glUniform1i(glGetUniformLocation(objProg, "normalMap"), 1);
            glUniform1i(glGetUniformLocation(objProg, "hasNormalMap"), 1);
        } else {
            glUniform1i(glGetUniformLocation(objProg, "hasNormalMap"), 0);
        }
        
        if(mat.roughMetTex) {
            glActiveTexture(GL_TEXTURE3);
            glBindTexture(GL_TEXTURE_2D, mat.roughMetTex);
            glUniform1i(glGetUniformLocation(objProg, "roughMetMap"), 3);
            glUniform1i(glGetUniformLocation(objProg, "hasRoughMetMap"), 1);
        } else {
            glUniform1i(glGetUniformLocation(objProg, "hasRoughMetMap"), 0);
        }
        
        if(mat.emissiveTex) {
            glActiveTexture(GL_TEXTURE4);
            glBindTexture(GL_TEXTURE_2D, mat.emissiveTex);
            glUniform1i(glGetUniformLocation(objProg, "emissiveMap"), 4);
            glUniform1i(glGetUniformLocation(objProg, "hasEmissiveMap"), 1);
        } else {
            glUniform1i(glGetUniformLocation(objProg, "hasEmissiveMap"), 0);
        }
        
        // Draw mesh
        glBindVertexArray(mesh.VAO);
        if(mesh.useIndices) {
            glDrawElements(GL_TRIANGLES, mesh.vertexCount, GL_UNSIGNED_INT, 0);
        } else {
            glDrawArrays(GL_TRIANGLES, 0, mesh.vertexCount);
        }
    }
}