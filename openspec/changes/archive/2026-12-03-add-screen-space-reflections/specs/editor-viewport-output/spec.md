# Spec Delta

## ADDED Requirements

### Requirement: Author the main view reflection request and inspect its accepted source

主 View 的 Renderer 面板 SHALL 通过现有场景编辑许可和 View 请求入口提供 Off、Low、High。面板 SHALL 分别显示当前请求、当前准备或不支持原因，以及同一 View/Scene 最近获接受的普通场景回执。该回执 SHALL 区分中性回退、仅建立历史和已进行追踪，给出对应实际档位、当前提交票据、追踪时使用的历史票据。尚无匹配回执时显示未确认。诊断画面的当前原因须可见，历史回执始终标明其来源；打开面板本身不产生反射需求。

#### Scenario: Preserve the request through orthographic and first-history frames

- **WHEN** 主 View 在正交相机下请求 High，随后以透视 Physical Lighting 连续接受两帧且有合格的环境镜面消费者，另一路也在独立渲染
- **THEN** 正交时保留 High 并显示当前投影不支持。第一个透视接受帧显示新历史和该次中性输入，下一接受帧显示 High 及真正被读取的前驱票据。迟到回执、另一 View 或一次安全 UI 显示均不能确认新的本路反射。
