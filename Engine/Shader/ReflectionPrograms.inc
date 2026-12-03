// 只有不透明 IBL 可消费反射. 复用 AO 的基底家族及有 IBL 的接触家族, 保持原程序的结构输入.
#define PHYSARA_AO_COLOR(Name, Pass) PHYSARA_REFLECTION_COLOR(Name) PHYSARA_REFLECTION_COLOR(Name##Ao)
#include "AmbientOcclusionPrograms.inc"
#undef PHYSARA_AO_COLOR
#define PHYSARA_CONTACT_COLOR(Name, Pass)
#define PHYSARA_CONTACT_COLOR_AO(Name, Pass) PHYSARA_REFLECTION_COLOR(Name##Contact) PHYSARA_REFLECTION_COLOR(Name##AoContact)
#include "ContactShadowPrograms.inc"
#undef PHYSARA_CONTACT_COLOR_AO
#undef PHYSARA_CONTACT_COLOR
