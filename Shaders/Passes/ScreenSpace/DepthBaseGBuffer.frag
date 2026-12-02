#version 450 core
#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_samplerless_texture_functions : require
#define PHYSARA_GBUFFER_COVERAGE
#include <Source/Passes/ScreenSpace/DepthBase.glsl>
