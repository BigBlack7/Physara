#version 450 core
#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_samplerless_texture_functions : require
// Forward 与 Forward+ 从紧凑表面的 alpha 读取覆盖和反射资格.
#include <Interface/Fragment.glsl>
#include <Source/ScreenSpace/ReflectionTrace.glsl>
