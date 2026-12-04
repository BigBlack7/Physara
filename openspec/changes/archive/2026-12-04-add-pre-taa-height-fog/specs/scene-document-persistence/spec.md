# Spec Delta

## ADDED Requirements

### Requirement: Persist height fog medium and main view quality in scene v1

`environment.heightFog` SHALL 为可省略的对象，缺省时 Scene 无雾介质。存在时 SHALL 完整包含以米计的 `baseHeightMeters`、以 m⁻¹ 计的 `densityPerMeter` 和 `heightFalloffPerMeter`、以米计的 `maxDistanceMeters` 及按线性 Rec.709/D65 RGB 排列的三数值 `scatterRadiance`。各值 SHALL 遵循 Scene 介质校验。场景环境贴图配置和雾介质可各自省略。

`mainView.requested.heightFog` SHALL 是可省略的字符串，支持 `off` 和 `analytic`，缺省为新建 View 的 Off。保存 Off 时省略请求字段，已配置的介质及其显式零参数 SHALL 按创建保存快照时的 Scene 值写出。Save 与 Save As SHALL 捕获 Scene 及主 View 的请求和版本。其它 View 的档位、实际雾状态、运行期原因、参数缓冲和票据 SHALL 保持为会话或图状态。

Open SHALL 原子恢复 Scene 介质与主 View 档位。已知字段的非法类型、未知或缺失成员、`null` 和越界数值 SHALL 定位到对应字段并拒绝候选，活动文档及最近接受的输出沿既有错误合同继续有效。

#### Scenario: Reopen a legacy v1 scene and a fog-only environment

- **WHEN** 打开旧 v1 文档，给 Scene 配置无环境贴图的高度雾，并在 Analytic 仍待确认时保存和重开，另检查有环境源且配置零消光的文件
- **THEN** 旧 v1 采用无介质和 Off。保存并重开后按捕获的版本恢复介质及 Analytic，实际档位在新帧确认。环境源和零消光可一起往返，介质显式零值保留。

#### Scenario: Reject a malformed fog field without publishing a partial document

- **WHEN** 打开含不合法的雾介质字段或未知雾档位的候选 v1 文档
- **THEN** Open 报告对应字段，活动 Scene、已确认路径、主 View 请求及已有结果保持其原身份。

## MODIFIED Requirements

### Requirement: Persist one optional scene environment request

v1 SHALL 支持可省略的顶层 `environment` 对象。对象存在时 SHALL 包含环境源配置、`heightFog` 介质或两者。省略对象表示这两项均未配置。环境源配置存在时 SHALL 完整包含受控的 `path`、从环境空间到世界空间的单位 xyzw `rotation`、有限非负 `intensity`、独立布尔用途 `lighting` 和 `sky`，其中至少一项用途为真。Open SHALL 从给定的项目根解析 `Assets/Environments` 下的普通文件，与当前 Open 操作核对实际源并固定有效 CPU 版本后才整体发布 Scene 与 View。解码失败、部分环境源配置或非法字段 SHALL 沿现有文档错误合同报告字段或资产。Save SHALL 捕获 Scene 的环境请求及对应文档版本，仅写下已配置的项。标定来自有效源，像素和有效 GPU 状态 SHALL 从拥有者获得。

#### Scenario: Reopen a v1 scene with or without an environment

- **WHEN** 先打开缺少 `environment` 的合法 v1 文件，再保存并重开具有合法非默认环境朝向、强度和单独天空用途的 v1 场景
- **THEN** 第一份文档恢复为未配置环境，后一份恢复所保存的环境请求和值，GPU 就绪状态按当前帧准备另行产生

#### Scenario: Reject an invalid environment without replacing the active document

- **WHEN** 待打开的 v1 文档提交越界环境路径、非法旋转或一个未能成为有效 CPU 版本的源
- **THEN** 打开报告对应的文件和字段或资产错误，先前活动 Scene、View 请求及文档路径仍有效
