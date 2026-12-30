# Spec Delta

## ADDED Requirements

### Requirement: Read a bounded project image without creating a load registration

为未登记来源提供的预览读取 SHALL 限于当前已确认项目中 `Assets/Textures` 的受支持 PNG、JPEG 与 `Assets/Environments` 的受支持 EXR。实际读取须重新核实项目身份、分类边界、普通文件及名称查找规则。结果 SHALL 将同一次完整读取的来源、内容指纹、像素和解释所需的元数据绑定在一起，沿用正式导入的格式、行序、通道、标定与单文件上限。

该读取 SHALL 受独立的并发及存储额度约束，不发布正式资产、不占用正式登记和导入作业名额、不改变正式加载与已有读者的状态。路径拒绝、文件错误、不支持、超限和取消均不得产生可用的部分版本。取消及过期结果不得回写新请求，退出须收拢仍在途的工作。

#### Scenario: Compare a read-only snapshot with a subsequent import

- **WHEN** 对未加载的 PNG、JPEG 和 EXR 取得预览输入，随后显式加载相同字节，另在正式登记满时请求一个可见的未登记来源
- **THEN** 来源、内容指纹、行序、像素解释及适用的标定与同字节正式导入一致。只读读取没有建立新登记，也没有挤掉任何已加载来源或占用正式导入额度

#### Scenario: Reject a redirected or unsupported preview input

- **WHEN** 枚举后原根或分类路径被换向，或输入来自错误分类、损坏、超出格式或字节上限
- **THEN** 越界文件正文不进入解码。各项拒绝能区分原因，均无可发布像素，不转向工作目录、随包同名文件或其它解码方式

#### Scenario: Cancel preview work without disturbing an explicit request

- **WHEN** 读取期间用户对同一文件发起正式加载、刷新或切换项目，旧预览完成或会话开始退出
- **THEN** 正式请求保留原身份与自身的完成结果，旧预览不更新登记或新项目。取消、失败和退出均按实际持有期归还额度
