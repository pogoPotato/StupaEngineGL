#pragma once
#include <glad/glad.h>

// Shader sources
extern const char* objVS;
extern const char* objFS;

extern const char* depthVS;
extern const char* depthFS;

extern const char* skyVS;
extern const char* skyFS;

extern const char* simpleVS;
extern const char* simpleFS;

extern const char* prepassVS, prepassFS;

// Shader program builder
unsigned int createProgram(const char* vertexSrc, const char* fragmentSrc);