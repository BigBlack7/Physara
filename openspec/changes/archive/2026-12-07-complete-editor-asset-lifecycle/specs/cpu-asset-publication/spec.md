# Spec Delta

## ADDED Requirements

### Requirement: Unload the catalog ownership of a published asset

显式卸载 SHALL 由 CPU 资产服务撤销当前登记及受其拥有的请求资格，释放目录持有的已发布载荷并归还有界登记容量。已有 Scene、编辑历史、文档快照或其他读者持有的不可变版本 SHALL 在其引用内继续有效，其载荷预算跟随真实引用归还。源失效用于刷新时 SHALL 继续保有最后有效记录，遵循现有发布合同。

同一来源重新加载 SHALL 取得可与仍保有的旧记录区分的运行期版本身份。活的来源与导入选项去重及相同内容复用合同 SHALL 在其当前登记寿命内适用。卸载后迟到的成功、失败和取消 SHALL 无法修改新登记、结果或诊断。该操作保持项目文件完整。

#### Scenario: Unload and reload while older versions have readers
- **WHEN** 当前已发布版本仍被读者固定，同源刷新尚在执行，随后卸载并在可用登记容量内重新加载同一来源
- **THEN** 旧读者的数据和身份仍有效。新结果使用区别于旧读者的版本身份。迟到的旧结果不能占据新状态，最后一个旧读者释放时其载荷预算随之归还

#### Scenario: Reclaim registration capacity without releasing a live reader
- **WHEN** 登记表达到容量后卸载其中一个已知来源，期间仍存在一份旧版本快照
- **THEN** 已让出的登记容量可用于另一合法来源，旧快照仍可读，并继续占用它实际保有的载荷额度
