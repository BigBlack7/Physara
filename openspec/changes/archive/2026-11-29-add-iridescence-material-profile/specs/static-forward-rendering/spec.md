# Spec Delta

## ADDED Requirements

### Requirement: Deliver iridescence on the three opaque render paths

有效 lit OPAQUE/MASK 材质的因子及有效厚度存在非零薄膜贡献的可能时，SHALL 选择与其清漆配置相符的薄膜颜色角色。因子为零，或按当前厚度来源确定各片元厚度皆为零时，SHALL 选择对应的既有基底颜色角色。活动槽的具体纹素可在薄膜颜色角色中产生零效果片元。Forward SHALL 用全灯表，Forward+ 与 Deferred ForwardExtension SHALL 用同一冻结 View 的 Froxel 候选及有效退路，消费实际获准的直接光、阴影和环境。

Deferred SHALL 保留既有四附件、D32 和 G3 合同。获胜薄膜表面在 SurfaceAux 提供基底 G1、G3 的 `0x0004` 及配对 Reverse-Z D32。扩展色在最终 D32 上等深合成进预曝光 HDR。深度、阴影、SurfaceAux 和独立诊断 SHALL 各自只准备与读取实际覆盖或表面需要的输入，薄膜强度及厚度图仅由薄膜颜色使用。MASK 孔洞、等深次序、双面和早期深度沿用共享可见性合同。

#### Scenario: Match the visible film, depth and masked coverage on all three paths

- **WHEN** 同一冻结场景含活动薄膜及清漆联用、无膜对照、同深度竞争以及交叠核心表面与 MASK 孔洞，使用相同灯、阴影、环境、相机和样本数在三路径正常提交
- **THEN** 扩展表面覆盖、D32、阴影和工作色符合登记的同输入参考，Deferred 写出获胜的基底 G1 和 G3，孔洞交还后方表面，核心光照不会重复着色薄膜像素

#### Scenario: Deliver independent material coverage without film color resources

- **WHEN** 一个 OPAQUE 和一个 MASK 薄膜 Primitive 同时参与独立表面或阴影请求，薄膜颜色包未就绪或专用纹理超过颜色预算
- **THEN** 按可用的独立角色交付匹配表面及深度。OPAQUE 不为 alpha 读取基色图，MASK 仍使用真实覆盖数据。薄膜槽及只被它们使用的顶点数据不增加这些请求的上传、图读取或准备前置
