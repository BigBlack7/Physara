#version 450 core
#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_samplerless_texture_functions : require
// Deferred 从最终 G3 读取核心或辅助片元的资格, 基底法线和粗糙度仍取同像素的 G1.
#define PHYSARA_REFLECTION_GBUFFER
#include <Interface/Fragment.glsl>
#include <Source/ScreenSpace/ReflectionTrace.glsl>
