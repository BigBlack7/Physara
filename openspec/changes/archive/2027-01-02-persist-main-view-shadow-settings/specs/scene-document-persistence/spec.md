# Spec Delta

## ADDED Requirements

### Requirement: Persist the main View ordinary shadow request in scene v1

v1 的 `mainView.requested.shadows` SHALL 为可省略对象。缺少整个对象时，主 View SHALL 恢复下表全部缺省值，与上个文档、设备和接触档位无关。对象存在时 SHALL 恰好包含以下八个字段。

| 字段 | 合法 JSON 值 | 缺省 |
|---|---|---|
| `enabled` | 布尔 | `false` |
| `filter` | 字符串 `hard` 或 `pcf` | `hard` |
| `edge` | 整数 256、512 或 1024，单位为 texel | 1024 |
| `shadowDistanceMeters` | 有限正数，单位为米 | 50 |
| `directionalCascades` | 整数 1 至 4 | 4 |
| `splitLambda` | 有限数，范围 `[0, 1]` | 0.5 |
| `transitionFraction` | 有限数，范围 `[0, 0.25]` | 0.05 |
| `byteBudget` | 整数 4194304、8388608、16777216 或 33554432，单位为字节 | 33554432 |

Save 和 Save As SHALL 在八项均为缺省时省略整个对象，否则写全捕获时的合法请求。关闭时也保留其它非缺省值。平级的 `contactShadows` SHALL 独立沿用原有档位和省略规则。文档不记录设备上限、实际分配、灯组诊断、帧票据或离屏请求。旧 v1 读取器仍按其未知字段规则拒绝含 `shadows` 的文件。

普通阴影编辑 SHALL 遵守主 View 请求的编辑许可、历史、内容保存点及异步版本合同。打开 SHALL 整体校验并安装场景与请求。显式 `null`、错误类型、缺项、未知或重复键、非法档位、越界或不可表示的数值 SHALL 使候选失败并给出文件及相关字段或键的原因。取消或安装失败时原文档、请求、预览、路径、历史与保存点保持有效。

#### Scenario: Restore independent shadow requests and previous v1 defaults

- **WHEN** 在使用 PCF 512 的文档后打开仅含 High 接触档位的旧 v1，保存副本，再打开两项均缺省的旧文件
- **THEN** 第一次普通阴影按完整缺省关闭，High 保留，副本省略 `shadows`。第二次两种阴影均关闭。旧文件的环境与其它请求按原合同恢复，打开本身不改写文件

#### Scenario: Save a disabled or not yet effective configuration

- **WHEN** 主 View 使用非缺省距离、级数、分割与过渡，选择 PCF 512、8 MiB 和 High，在普通阴影关闭时另存，再开启并在新受光结果尚未确认时保存另一副本，分别在新进程重开
- **THEN** 两份文件都恢复完整八项与 High，只有开关不同。相机、路径、环境、曝光和调色各自保持保存值。诊断选择和最近的有效质量没有写入任一份文件

#### Scenario: Reject a malformed replacement without leaving the current diagnostic

- **WHEN** 当前作品正在查看阴影诊断，尝试打开 `shadows` 为 `null`、缺少 `filter`、含未知键、重复键、非法边长、非正距离、越界过渡或无效预算的各份候选，另一次在安装前取消
- **THEN** 每个非法候选整体拒绝，即使普通阴影关闭也能定位问题。取消和拒绝均保留原作品及其诊断、选择、历史与保存点，没有局部应用另一份接触请求

#### Scenario: Keep a newer edit independent of the captured save

- **WHEN** 保存后继续关闭的操作已捕获 PCF 512，写入期间改为 1024，待写入成功后撤销再重做
- **THEN** 磁盘和新基线对应 512。当前 1024 仍标为未保存，旧关闭不执行。撤销回 512 消除星号，重做恢复星号，两次都不复活旧决定。只查看级联或灯面不产生历史或修改标记
