# View Preparation Delta

## ADDED Requirements

### Requirement: Prepare ambient occlusion only for a live opaque lighting consumer

每个 View SHALL 独立持有并冻结合法的屏幕 AO 请求。缺省为关闭、Medium、半径 0.30 m、bias 0.01 m 和强度 1。请求 SHALL 支持 Low、Medium 和 High，有限半径 `[0.01,5]` m、有限 bias `[0,0.5 × radius]` m 和有限强度 `[0,2]`。请求整体通过当前 View 的身份和数值校验后才可应用。被拒绝的请求 SHALL 给出可定位原因并保留原请求。

只有开启且强度大于零的正常单样本 Physical Lighting、具备 IBL 且当轮选中的不透明颜色计划实际含相应读者时，才 SHALL 为该 View 准备 AO。关闭或无适用读者时 SHALL 省去 AO 专属角色、图节点、附加资源和上传。共享表面与深度层级由所有其它实际读者独立决定。AO 所需的输入、程序、绑定和图资源 SHALL 与该 View 本轮实际策略、相机和矩形配对。

AO 专属准备或提交前容量无法满足时，SHALL 以可定位原因选择同一 View 的单位屏幕可见性方案，前提是该普通颜色方案符合自身接受合同。重建各组候选时 SHALL 按当前选择和实际活跃读者重新评价资源及上传需求。缺少合法匹配颜色的尝试 SHALL 沿该 View 已有失败合同处理。未影响的 View 及其它图读者按自己的合同继续交付。

#### Scenario: Prune ambient occlusion work while keeping another live reader

- **WHEN** 主 View 先交付有效 AO，随后关闭、将强度设零或切换为没有间接不透明颜色消费的模式，同时一个独立 View 继续有有效 AO 需求，或者主 View 仍有可见的合法层级预览
- **THEN** 主 View 采用单位屏幕可见性和对应状态。该 View 的 SAO 专属生产、绑定及上传不再存活。层级预览只保有实际请求的前缀。独立 View 继续依自己的栅格、相机和档位交付。

#### Scenario: Accept neutral color and recover on the affected view

- **WHEN** 同一场景的两路正常颜色具备各自的 AO 需求，其中一路的 AO 专属准备或已确认的容量准入失败，但对应中性方案仍可正常接受，随后资源恢复
- **THEN** 受影响 View 保留请求并显示具体原因，在成功票据上确认实际采用的单位屏幕可见性。对端仍沿自己的有效计划独立交付。当前请求的完整 AO 就绪且匹配颜色被接受后，受影响 View 确认实际启用。

### Requirement: Confirm ambient occlusion with the accepted color that consumed it

当前准备结果和最后接受的实际 AO 状态 SHALL 可独立辨认。有效 AO 参数、实际档位、工作范围及参与生产的程序身份 SHALL 与本 View 的普通 HDR、实际路径、布局和完整正常提交一并确认。预览专属程序、未消费或失败候选、安全 UI 及其他 View 的回执均无权确认本 View 的 AO。

实际生效的开启、关闭与退路、使用中的参数或生产程序身份变化 SHALL 随该 View 最新正常接受记录按现有生产语义结算兼容前驱。纯相机连续位姿或曝光变化沿现有兼容规则处理。仅预览、未使用的程序、以及实际一直为中性时的 AO 参数修改 SHALL 保持原有兼容性。此合同应用于已有生产记录。

#### Scenario: Keep actual AO identity through an unaccepted candidate and a later switch

- **WHEN** 一个 View 已接受 AO，修改生效参数或已用程序后首个候选未被接受，随后合法的普通颜色使用新的 AO 或确认中性退路，另一个 View 的实际计划保持兼容
- **THEN** 未接受的候选保留原有效值与票据。该 View 成功确认实际生产变化后才结算兼容前驱，对端继续依自己的匹配票据。仅更换预览程序或在持续中性期间修改参数时，兼容生产可以继续使用其前驱。
