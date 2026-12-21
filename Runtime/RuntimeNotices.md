# Physara 运行包来源与许可通知

## Forward 参考资产

下表四项为 Physara 第一方原创资产。维护者允许在 Physara 及其衍生版本中使用、复制和修改这四项参考资产，并随项目分发原件及修改件。单独分发或在其他项目中使用须另行取得维护者授权。

| 资产 | SHA-256 |
|---|---|
| `Assets/Scenes/ForwardReference.scene.json` | `da5a26a3e365d3e9c0f6ca4532099ac25f62cc94bbdc77cbbd2a9132521c22d0` |
| `Assets/Models/ForwardReference/Reference.gltf` | `f976c234a38aeb607be9f5ebc0647f826dedf4c6d0ac3bec0a898a3999d72f90` |
| `Assets/Models/ForwardReference/Geometry.bin` | `ef2c9b2d386c9645b61c2bbfb3176af7b165ca55ced9fee5548c14bb31c5facb` |
| `Assets/Environments/ForwardReference.exr` | `8d5e5c29f59a35a5d14239829e7c434ebba01bdad065c88d8b98b76c260108cf` |

glTF scene 0 的固定 `sourceVersion` 为 `19bc38d466634badb6be69ccd70f5be73d79dfe9c0bda7f5c5a51d6ef1495700`。文本输入按 LF 固定；工程所用 SHA-256 基于实际开出的文件字节。

## 工作区与窗口图标

下列 13 张 PNG 由 ChatGPT 生成。维护者确认有权授权，允许随 Physara 及其衍生版本使用、复制、修改和分发。
源码位于 `Assets/Editor/`，安装版位于程序同目录下的 `Resources/Editor/`，按原始字节核对。

| 文件 | SHA-256 |
|---|---|
| `icon_file.png` | `054089ed191e5f0375819689136b44c5a8dc8122ce1468890cfa683fdd86e6a1` |
| `icon_folder.png` | `23215660a8b3901ef34ed9a889b0b86cdb88f48534bd00f73de1c16055e26c96` |
| `icon_info.png` | `dcfaa4d811efda9e18917ee15239b60a0dffb7e9c02f8f95c18a1354ef703207` |
| `icon_light.png` | `e683c29840efe15d9e4e6b65d2a3084337f05b97af62e7c68315adcf2f1a9d1c` |
| `icon_mesh.png` | `7c2d7e48b67019fb04779a26cd26b656be160b075e5ab33b8c4053abd446aaba` |
| `icon_panel.png` | `909510407f185f01949045fb1dc1c71f54cd7f226bcd58ff367792a6311c2689` |
| `icon_physara.png` | `c73312ebd41389c12dc471272776ed8fc55bccacc125d884337f45b316ee1075` |
| `icon_rotation.png` | `5760a18327324a8e68844b734e13b6f88d93a75d7478ad5c7789ee297e433cdd` |
| `icon_scale.png` | `4fb2ac2f832da8040d66e9ed94bc5ef261472420f1db318b0c83c93418b6bce6` |
| `icon_scene.png` | `f1c8a3d5ab0e001c56cc9106c0453a62660f54d457e0cbfa7838f23946ceefd4` |
| `icon_shortcut.png` | `8718d6e875e06805a41bba037900f5be4db835b5cab318d4343bd1759c04ee42` |
| `icon_texture.png` | `bc2b032e9c2aae47a458426f6cc6f8f7732ffe729ffffe9c2c98ca1dbf6f61e4` |
| `icon_translate.png` | `4b04893c187dd3a9d5c8f5c2fd18001a26ff70bd8ace904ad76014de66a3d634` |

## 上游来源和随附文件

下表目录相对本文件所在的 `Licenses`。可离线阅读各许可文件，版本链接供追溯上游来源。源码头中的补充通知列在下文。Physara 的 RHI 移植沿用 NVIDIA 原始声明，未将 NVRHI 参考工程作为程序库链接。

| 组件 | 固定来源 | 许可与通知 |
|---|---|---|
| `entt` | v4.0.0 / [85c6bba014049b5de8fad49d25424df2f1f6a8c1](https://github.com/skypjack/entt/tree/85c6bba014049b5de8fad49d25424df2f1f6a8c1) | MIT，见 LICENSE |
| `filament-display` | 固定快照 / [b4dfdb073d5543d8569d37e0ee26f79cf794db14](https://github.com/google/filament/tree/b4dfdb073d5543d8569d37e0ee26f79cf794db14) | Apache-2.0，色域映射含嵌入 MIT 声明 |
| `glad` | v2.0.8 / [73db193f853e2ee079bf3ca8a64aa2eaf6459043](https://github.com/Dav1dde/glad/tree/73db193f853e2ee079bf3ca8a64aa2eaf6459043) | 生成器 MIT，生成代码及平台头见下文和 glad/LICENSES |
| `glfw` | 3.5.1 / [d9d6f0f1f967807ffade6598ea9a631ebaf37a56](https://github.com/glfw/glfw/tree/d9d6f0f1f967807ffade6598ea9a631ebaf37a56) | Zlib，见 LICENSE.md |
| `glslang` | 16.6.0 / [e1b562a8bed273a02f30b59b66a5d499793cede5](https://github.com/KhronosGroup/glslang/tree/e1b562a8bed273a02f30b59b66a5d499793cede5) | 多许可, 见 LICENSE.txt、LICENSES 及各源文件声明 |
| `glm` | 1.0.3 / [8d1fd52e5ab5590e2c81768ace50c72bae28f2ed](https://github.com/g-truc/glm/tree/8d1fd52e5ab5590e2c81768ace50c72bae28f2ed) | MIT 或 Happy Bunny，见 copying.txt |
| `imgui` | v1.93.0-docking / [b916186e66aa3c02b72c6ca17455516512ed8049](https://github.com/ocornut/imgui/tree/b916186e66aa3c02b72c6ca17455516512ed8049) | MIT，见 LICENSE.txt |
| `imguizmo` | 固定源码快照 / [105e4fde45e4e74aae8973d98750820ef7aca7e2](https://github.com/CedricGuillemet/ImGuizmo/tree/105e4fde45e4e74aae8973d98750820ef7aca7e2) | MIT，见 LICENSE |
| `json` | v3.12.0 / [55f93686c01528224f448c19128836e7df245f72](https://github.com/nlohmann/json/tree/55f93686c01528224f448c19128836e7df245f72) | MIT，见 LICENSE.MIT 及下文单头署名 |
| `mikktspace` | 固定源码快照 / [3e895b49d05ea07e4c2133156cfa94369e19e409](https://github.com/mmikk/MikkTSpace/tree/3e895b49d05ea07e4c2133156cfa94369e19e409) | Zlib，原文见下文 |
| `nvrhi` | 参考快照 / [6b96fb03e07539f08327aea76c56d55f1de9d906](https://github.com/NVIDIA-RTX/NVRHI/tree/6b96fb03e07539f08327aea76c56d55f1de9d906) | RHI 移植使用的 MIT 许可见 LICENSE.txt |
| `spdlog` | v1.17.0 / [79524ddd08a4ec981b7fea76afd08ee05f83755d](https://github.com/gabime/spdlog/tree/79524ddd08a4ec981b7fea76afd08ee05f83755d) | MIT，含 include/spdlog/fmt/bundled/fmt.license.rst |
| `spirv-cross` | vulkan-sdk-1.4.363.0 / [f11ba9f0b21ba8fc15153d50a2a1ae31ab1cf8f7](https://github.com/KhronosGroup/SPIRV-Cross/tree/f11ba9f0b21ba8fc15153d50a2a1ae31ab1cf8f7) | Apache-2.0 或 MIT 及所附第三方许可, 见 LICENSE、LICENSES |
| `spirv-headers` | 固定源码快照 / [496543121ce6419f23d6fa5d7194ba66c36212d2](https://github.com/KhronosGroup/SPIRV-Headers/tree/496543121ce6419f23d6fa5d7194ba66c36212d2) | MIT 及 LICENSE 列出的例外, 保留 REUSE 归属声明 |
| `spirv-tools` | 固定源码快照 / [ef96ed763b43b59b33b31b362f09a02b729fa1c9](https://github.com/KhronosGroup/SPIRV-Tools/tree/ef96ed763b43b59b33b31b362f09a02b729fa1c9) | Apache-2.0, 见 LICENSE |
| `stb` | 固定源码快照 / [a7d4c2175630e1ea5b6f8dd00ab96fed0b97b96d](https://github.com/nothings/stb/tree/a7d4c2175630e1ea5b6f8dd00ab96fed0b97b96d) | MIT 或公有领域，见 LICENSE |
| `tinyexr` | v3.2.0 / [6f470c9ab24bf3992bc512ce07e8ecb00d9bf105](https://github.com/syoyo/tinyexr/tree/6f470c9ab24bf3992bc512ce07e8ecb00d9bf105) | BSD-3-Clause；miniz 为 MIT，见 LICENSE、NOTICE、源码头 |
| `tinygltf` | v3.0.1 / [0d9ce1a9561688c6c6e7471430d15a50a0b15f1a](https://github.com/syoyo/tinygltf/tree/0d9ce1a9561688c6c6e7471430d15a50a0b15f1a) | MIT，见 LICENSE |
| `vulkan-headers` | v1.4.357 / [e3b1eec08173d6b825cd3ac88c885a63b621504a](https://github.com/KhronosGroup/Vulkan-Headers/tree/e3b1eec08173d6b825cd3ac88c885a63b621504a) | Vulkan C 核心头、平台与视频传递头。见 LICENSE.md 和 LICENSES 下的 Apache-2.0.txt、MIT.txt，按各头文件的 SPDX 声明适用 |

编译使用的 Vulkan-Headers 固定快照保留以下署名。

- `vulkan/vulkan_core.h` 与传递包含的 `vk_video/*.h` 使用 Copyright 2015-2026 The Khronos Group Inc.
- `vulkan/vk_platform.h` 使用 Copyright 2014-2026 The Khronos Group Inc.

GLFW 的 Win32 入口导出混合显卡高性能偏好。Physara 修改了 Win32 窗口过程，在普通光标重新进入客户区时保留与缓存坐标相同的首次位置通知。Windows 提供 DXGI 等系统接口，OpenGL 与 Vulkan 的驱动、系统加载器和可选验证层由运行环境提供，均未随包复制。

## GLAD 生成代码与 Khronos 平台头

GLAD 2.0.8 生成的 `gl.c` 和 `glad/gl.h` 用于 OpenGL 4.6 Core 加载。以下是这两份文件的生成代码声明。生成器本身的许可保留在 `glad/LICENSE`。

```text
SPDX-License-Identifier: (WTFPL OR CC0-1.0) AND Apache-2.0
```

离线正文见 `glad/LICENSES/WTFPL.txt`、`glad/LICENSES/CC0-1.0.txt` 和 `filament-display/LICENSE`（Apache 2.0）。前两份取自 SPDX license-list-data v3.26.0 的 [WTFPL](https://spdx.org/licenses/WTFPL.html) 与 [CC0-1.0](https://spdx.org/licenses/CC0-1.0.html)。配套的 `KHR/khrplatform.h` 保留以下声明。

```text
/*
** Copyright (c) 2008-2018 The Khronos Group Inc.
**
** Permission is hereby granted, free of charge, to any person obtaining a
** copy of this software and/or associated documentation files (the
** "Materials"), to deal in the Materials without restriction, including
** without limitation the rights to use, copy, modify, merge, publish,
** distribute, sublicense, and/or sell copies of the Materials, and to
** permit persons to whom the Materials are furnished to do so, subject to
** the following conditions:
**
** The above copyright notice and this permission notice shall be included
** in all copies or substantial portions of the Materials.
**
** THE MATERIALS ARE PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
** EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
** MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
** IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY
** CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,
** TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE
** MATERIALS OR THE USE OR OTHER DEALINGS IN THE MATERIALS.
*/
```

## nlohmann/json 单头中的独立署名

以下各段保留 `json.hpp` 标注的版权信息。MIT 许可正文见 `json/LICENSE.MIT`，Apache 2.0 见 `filament-display/LICENSE`。

- Hedley 宏提供编译器适配，2016 - 2021 Evan Nemerson <evan@nemerson.com>（MIT）。
- 场景与报告序列化的 UTF-8 解码基于 Björn Hoehrmann 的实现，Copyright (c) 2008-2009 Bjoern Hoehrmann <bjoern@hoehrmann.de>（MIT）。单头版本使用 std::array。
- 浮点数转文本使用 Grisu2，Copyright (c) 2009 Florian Loitsch（MIT）。
- 2018 The Abseil Authors。单头中注明的 Apache 2.0 序列模板来自 [Abseil utility.h](https://github.com/abseil/abseil-cpp/blob/10cb35e459f5ecca5b2ff107635da0bfa41011b4/absl/utility/utility.h)。该代码位于旧版 C++ 兼容分支，本工程 C++20 使用标准库的 index_sequence 等模板。

## 内嵌字体、界面与移植

Dear ImGui 的默认字形数据来自 `imgui_draw.cpp`。两份字体按 MIT 许可提供，许可正文见 `imgui/LICENSE.txt`。

- ProggyClean.ttf — Copyright (c) 2004, 2005 Tristan Grimmer. https://github.com/bluescan/proggyfonts
- ProggyForever-Regular-minimal.ttf — Copyright (c) 2026 Disco Hello, Copyright (c) 2019,2023 Tristan Grimmer. https://github.com/ocornut/proggyforever

ImGui 日文字形范围数据来源为日本文化厅常用汉字表和法务省人名用汉字表，按 CC BY 4.0 标注，正文见 `spirv-cross/LICENSES/CC-BY-4.0.txt`。来源见 https://www.bunka.go.jp/kokugo_nihongo/shisaku/joho/joho/kijun/naikaku/kanji/ 和 http://www.moj.go.jp/MINJI/minji86.html 。

RHI 移植文件保留以下各版声明，许可正文见 `nvrhi/LICENSE.txt`。

```text
Copyright (c) 2014-2021, NVIDIA CORPORATION. All rights reserved.
Copyright (c) 2021, NVIDIA CORPORATION. All rights reserved.
Copyright (c) 2024, NVIDIA CORPORATION. All rights reserved.
```

## 模型与图像

### MikkTSpace

```text
/**
 *  Copyright (C) 2011 by Morten S. Mikkelsen
 *
 *  This software is provided 'as-is', without any express or implied
 *  warranty.  In no event will the authors be held liable for any damages
 *  arising from the use of this software.
 *
 *  Permission is granted to anyone to use this software for any purpose,
 *  including commercial applications, and to alter it and redistribute it
 *  freely, subject to the following restrictions:
 *
 *  1. The origin of this software must not be misrepresented; you must not
 *     claim that you wrote the original software. If you use this software
 *     in a product, an acknowledgment in the product documentation would be
 *     appreciated but is not required.
 *  2. Altered source versions must be plainly marked as such, and must not be
 *     misrepresented as being the original software.
 *  3. This notice may not be removed or altered from any source distribution.
 */
```

### TinyEXR 中的 OpenEXR 代码

另见 `tinyexr/NOTICE` 和 `tinyexr/deps/miniz/LICENSE`。PIZ 部分也注明 Copyright (c) 2004, Industrial Light & Magic, a division of Lucas Digital Ltd. LLC (3 clause BSD license).

```text
// Copyright (c) 2002, Industrial Light & Magic, a division of Lucas
// Digital Ltd. LLC
//
// All rights reserved.
//
// Redistribution and use in source and binary forms, with or without
// modification, are permitted provided that the following conditions are
// met:
// *       Redistributions of source code must retain the above copyright
// notice, this list of conditions and the following disclaimer.
// *       Redistributions in binary form must reproduce the above
// copyright notice, this list of conditions and the following disclaimer
// in the documentation and/or other materials provided with the
// distribution.
// *       Neither the name of Industrial Light & Magic nor the names of
// its contributors may be used to endorse or promote products derived
// from this software without specific prior written permission.
//
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
// "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
// LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
// A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
// OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
// SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
// LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
// DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
// THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
// (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
// OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
```

### TinyGLTF C11 的数字转换

Physara 对固定版 TinyGLTF C11 做了按需元数据读取和解析预算适配。以下为 `tinygltf_json_c.h` 中的来源说明及所列 Boost 许可正文。

```text
/*
 * Floating-point conversion attribution:
 *
 * - JSON number parsing in this C11 port is based on fast_float.
 *   Upstream: https://github.com/fastfloat/fast_float
 *   Copyright (c) 2021 The fast_float authors.
 *   License: Apache License 2.0, MIT License, or Boost Software License 1.0.
 *
 * - JSON number serialization in this C11 port is based on Dragonbox-style
 *   shortest round-trippable binary floating-point to decimal conversion.
 *   Upstream: https://github.com/jk-jeon/dragonbox
 *   Copyright 2020-2024 Junekey Jeon.
 *   License: Apache License 2.0 with LLVM Exceptions, or Boost Software
 *   License 1.0.
 */
```

```text
Boost Software License - Version 1.0 - August 17th, 2003

Permission is hereby granted, free of charge, to any person or organization
obtaining a copy of the software and accompanying documentation covered by
this license (the "Software") to use, reproduce, display, distribute,
execute, and transmit the Software, and to prepare derivative works of the
Software, and to permit third-parties to whom the Software is furnished to
do so, all subject to the following:

The copyright notices in the Software and this entire statement, including
the above license grant, this restriction and the following disclaimer,
must be included in all copies of the Software, in whole or in part, and
all derivative works of the Software, unless such copies or derivative
works are solely in the form of machine-executable object code generated by
a source language processor.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE, TITLE AND NON-INFRINGEMENT. IN NO EVENT
SHALL THE COPYRIGHT HOLDERS OR ANYONE DISTRIBUTING THE SOFTWARE BE LIABLE
FOR ANY DAMAGES OR OTHER LIABILITY, WHETHER IN CONTRACT, TORT OR OTHERWISE,
ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
DEALINGS IN THE SOFTWARE.
```

## 显示和屏幕效果

### Filament 显示适配与色域裁剪

CPU 和 Shader 适配来自上表 Filament 固定版本。Apache 2.0 正文见 `filament-display/LICENSE`。

```text
/*
 * Copyright (C) 2020 The Android Open Source Project
 * Copyright (C) 2021 The Android Open Source Project
 * Licensed under the Apache License, Version 2.0 (the "License");
 * see ThirdParty/filament-display/LICENSE or http://www.apache.org/licenses/LICENSE-2.0.
 * This file adapts ToneMapper.cpp, ColorSpaceUtils and details/ColorGrading.cpp from
 * Filament b4dfdb073d5543d8569d37e0ee26f79cf794db14. The gamut clip is based on
 * https://bottosson.github.io/posts/gamutclipping/ and retains its notice below.
 *
 * Copyright (c) 2021 Björn Ottosson
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 */
```

### FXAA

从同版 Filament 的 FXAA 3.11 G3D 分支适配，保留原始声明。

```text
/**
  G3D version of FXAA. See copyright and warranty statement below.

  G3D Innovation Engine http://casual-effects.com/g3d
  Copyright 2000-2018, Morgan McGuire
  All rights reserved
  Available under the BSD License
*/

/*============================================================================


                    NVIDIA FXAA 3.11 by TIMOTHY LOTTES
               (modified for G3D with bug fixes and PC GLSL preamble)

------------------------------------------------------------------------------
COPYRIGHT (C) 2010, 2011 NVIDIA CORPORATION. ALL RIGHTS RESERVED.
------------------------------------------------------------------------------
TO THE MAXIMUM EXTENT PERMITTED BY APPLICABLE LAW, THIS SOFTWARE IS PROVIDED
*AS IS* AND NVIDIA AND ITS SUPPLIERS DISCLAIM ALL WARRANTIES, EITHER EXPRESS
OR IMPLIED, INCLUDING, BUT NOT LIMITED TO, IMPLIED WARRANTIES OF
MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE. IN NO EVENT SHALL NVIDIA
OR ITS SUPPLIERS BE LIABLE FOR ANY SPECIAL, INCIDENTAL, INDIRECT, OR
CONSEQUENTIAL DAMAGES WHATSOEVER (INCLUDING, WITHOUT LIMITATION, DAMAGES FOR
LOSS OF BUSINESS PROFITS, BUSINESS INTERRUPTION, LOSS OF BUSINESS INFORMATION,
OR ANY OTHER PECUNIARY LOSS) ARISING OUT OF THE USE OF OR INABILITY TO USE
THIS SOFTWARE, EVEN IF NVIDIA HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH
DAMAGES.

*/
```

### 屏幕空间反射

```text
// Code adapted from McGuire and Mara, Efficient GPU Screen-Space Ray Tracing, Journal of Computer
// Graphics Techniques, 2014.
//
// Copyright (c) 2014, Morgan McGuire and Michael Mara
// All rights reserved.
//
// Redistribution and use in source and binary forms, with or without modification, are permitted
// provided that the following conditions are met:
//
// 1. Redistributions of source code must retain the above copyright notice, this list of
//    conditions and the following disclaimer.
// 2. Redistributions in binary form must reproduce the above copyright notice, this list of
//    conditions and the following disclaimer in the documentation and/or other materials provided
//    with the distribution.
//
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR
// IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY
// AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR
// CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
// CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
// SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
// THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
// OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
// POSSIBILITY OF SUCH DAMAGE.
```

## Shader 编译与转换

### glslang

随附 `glslang/LICENSE.txt` 及 `glslang/LICENSES`。保留源码中的版权声明如下。

```text
Copyright (C) 1984, 1989-1990, 2000-2015, 2018-2021 Free Software Foundation, Inc.
Copyright (C) 2002-2005  3Dlabs Inc. Ltd.
Copyright (c) 2002-2010 The ANGLE Project Authors.
Copyright (c) 2002, NVIDIA Corporation.
Copyright (C) 2012-2013 LunarG, Inc.
Copyright (C) 2012-2015 LunarG, Inc.
Copyright (C) 2012-2016 LunarG, Inc.
Copyright (C) 2013 LunarG, Inc.
Copyright (c) 2013 The Khronos Group Inc.
Copyright (C) 2013-2016 LunarG, Inc.
Copyright (C) 2014 LunarG, Inc.
Copyright (C) 2014-2015 LunarG, Inc.
Copyright (C) 2014-2016 LunarG, Inc.
Copyright (c) 2014-2016 The Khronos Group Inc.
Copyright (c) 2014-2017 The Khronos Group Inc.
Copyright (c) 2014-2020 The Khronos Group Inc.
Copyright (C) 2015-2016 Google, Inc.
Copyright (c) 2015-2016 The Khronos Group Inc.
Copyright (C) 2015-2018 Google, Inc.
Copyright (C) 2015-2020 Google, Inc.
Copyright (C) 2016 Google, Inc.
Copyright (C) 2016 LunarG, Inc.
Copyright (C) 2016-2017 LunarG, Inc.
Copyright (C) 2017 ARM Limited.
Copyright (C) 2017 LunarG, Inc.
Copyright (C) 2017, 2019 ARM Limited.
Copyright (C) 2017, 2022-2024 Arm Limited.
Copyright (C) 2017, 2022-2025 Arm Limited.
Copyright (C) 2018 Google, Inc.
Copyright (c) 2018 The Khronos Group Inc.
Copyright (C) 2018-2020 Google, Inc.
Copyright (C) 2020 Google, Inc.
Copyright (c) 2020 The Khronos Group Inc.
Copyright (c) 2021 The Khronos Group Inc.
Copyright (C) 2022-2024 Arm Limited.
Copyright (C) 2022-2025 Arm Limited.
Copyright (c) 2022, 2025 ARM Limited
Copyright (C) 2023 LunarG, Inc.
Copyright (c) 2023, Mobica Limited
Copyright (C) 2025 Jan Kelemen
Copyright(C) 2021 Advanced Micro Devices, Inc.
Modifications Copyright (C) 2020 Advanced Micro Devices, Inc. All rights reserved.
Modifications Copyright (C) 2020-2021 Advanced Micro Devices, Inc. All rights reserved.
Modifications Copyright (C) 2024 Ravi Prakash Singh.
Modifications Copyright (C) 2024, 2026 Valve Corporation.
Modifications Copyright (C) 2026 Valve Corporation.
```

### SPIRV-Cross 与 SPIRV-Headers

声明摘自所用版本的 GLSL 转换、公共头和枚举文件。另见 `spirv-cross/LICENSE`、`spirv-cross/LICENSES` 和 `spirv-headers/LICENSE`。

```text
Copyright 2015-2021 Arm Limited
Copyright 2016-2021 Arm Limited
Copyright 2018-2021 Arm Limited
Copyright 2019-2021 Hans-Kristian Arntzen
Copyright 2014-2016,2021 The Khronos Group, Inc.
Copyright (c) 2018-2024 The Khronos Group Inc.
Copyright: 2014-2024 The Khronos Group Inc.
SPDX-FileCopyrightText: 2014-2024 The Khronos Group Inc.
SPDX-FileCopyrightText: 2015-2024 The Khronos Group Inc.
SPDX-FileCopyrightText: 2018-2026 The Khronos Group Inc.
SPDX-FileCopyrightText: 2020-2024 The Khronos Group Inc.
SPDX-FileCopyrightText: 2022-2026 Arm Ltd.
SPDX-FileCopyrightText: 2025 Arm Ltd.
```
