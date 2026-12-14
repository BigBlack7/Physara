# Code Review

[当前工作](Iteration.md#current-stage) · [审查规范](../.agents/skills/physara-review/SKILL.md) · [注释标准](../.agents/skills/physara-cpp/SKILL.md#annotation) · [调度表](Iteration/AgentModels.md#review-tier)

<a id="handoff"></a>
## 本轮交接

| 项目 | 记录 |
|---|---|
| 状态、轮次与下一责任人 | 未启动 |
| 完整任务编号、change 与审查边界 | — |
| A / B 会话及候选版本 | 基准 commit、相关暂存与未暂存差异、未跟踪输入 |
| A 建议的审查档位 | 档位、建议模型、决定性风险 |
| B 实际审查配置 | 首审与复核的档位、模型、推理级别，待维护者确认 |
| 检查入口、覆盖与限制 | 区分实跑、复用、未覆盖和不适用，链接实际输入与结果 |

<a id="问题与整改"></a>
## 审查发现与整改

尚无审查结论。以下仅为条目格式。无发现也须记录覆盖与结论。

```markdown
### CR-001 [P1] 标题

- 位置与依据
- 触发条件、实际结果、影响与证据
- 期望结果及验证要求
- [ ] A 已整改并自检
- A 修正与证据
- [ ] B 已复核通过
- B 复核、回归与注释结论
```

## B 的注释覆盖

| 文件或模块 | 职责与接口合同 | 流程、失败状态与剩余缺口 |
|---|---|---|
| — | — | — |

## B 的验收

- 版本与正式问题处置　尚未验收
- 代码正确性与证据　待核对
- 注释可读性与未覆盖项　待核对

A 将最终验证记入 change tasks，按[归档顺序](Iteration/Workflow.md#iteration-close)留存签收记录后复位。
