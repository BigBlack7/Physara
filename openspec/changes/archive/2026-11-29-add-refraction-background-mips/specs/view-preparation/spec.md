# View Preparation Delta

## ADDED Requirements

### Requirement: Scope the refraction background to the live view graph

折射背景 SHALL 由当前 View 的合格颜色消费者请求，随同该 View 的冻结渲染布局、相机及工作色版本交付。首个交付 profile 为正常单样本 Physical Lighting。普通颜色计划无对应需求时不声明分支，已声明分支仅在图中有存活读者时执行所需生产者并占用物理槽。仅表面、有效诊断、隐藏及无有效布局的请求 SHALL 继续按其已有计划工作。普通 Alpha Blend 仍以合成工作色为目的色。

背景 SHALL 是图内瞬态数据，提交保留只供实际在途访问。图池 SHALL 按存活计划的完整描述和已承诺、已录制或在途容量准入。Resize、隐藏恢复或跨 View 独立消费 SHALL 使用各自新图的当前布局、曝光及输出版本。兼容存储只有在原访问真正完成且持有已解除时才可再借出。背景无跨帧导出。ReflectionHdr、配对历史深度及 TaaHdr 的分配与发布由它们各自启用的消费者驱动。

所需背景未能准入、生成或交付时，本次候选 SHALL 沿现有失败合同返回原因及保留相应的上一接受记录。已发前缀 SHALL 按原录制及真实完成条件退休。恢复后只有本 View 的匹配正常提交能确认其新场景结果。

#### Scenario: Remove work without a surviving background consumer
- **WHEN** 正常图只有普通颜色及排序透明，或声明了背景但其唯一采样分支没有可达的输出。另有仅表面或诊断请求
- **THEN** 无背景复制、生成及物理槽进入实际执行计划，仍可见的表面预览按存活计划和当时的池占用准入，现有各路的匹配消费照常交付。当前工作不生成折射历史或新增时域历史资源

#### Scenario: Resize and resume without borrowing in-flight contents
- **WHEN** 某 View 的背景仍由未完成的提交持有时，隐藏该 View 后以新渲染尺寸、有效矩形或曝光恢复，同帧另一 View 也有有效背景消费者
- **THEN** 隐藏的图无该 View 的新背景工作，CPU 图回调预留以本轮选中的 View 为准。恢复时每个 View 的采样结果对应各自的现行布局和曝光，原资源及其计量保持至真正完成和释放，恢复成功后由各自匹配的提交确认

#### Scenario: Preserve the accepted output when background work fails
- **WHEN** 有存活采样需求，但其背景存储超出可用容量或生产命令失败，随后限制解除并重试
- **THEN** 失败的候选报告相关原因且无新成功输出，已发工作继续受到提交保活保护。重试用当前输入重新产生背景，只有完整成功的新提交更新接受记录
