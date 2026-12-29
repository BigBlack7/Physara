## ADDED Requirements

### Requirement: Attribute each fixed-input run to its resolved project

已开始的固定采样 SHALL 在既有 UTF-8 JSON 报告中区分显式项目请求、开发默认和安装默认，并保留可得的原始请求目录与经过确认的实际项目根。成功报告 SHALL 能将该根与同一次运行的场景请求路径、实际打开的相对路径、场景及资产摘要、程序配置、exe 和已加载 Shader 身份对应。现有路径字段的含义、票据、计数和计时口径保持不变。

失败时 SHALL 保留首因和已知事实，尚未解析的根、尚未打开的场景及不可得的来源明确表示为未知。不得用请求值、其他项目、当前目录或默认根填充未确认结果。

#### Scenario: Compare runs with identical relative scene paths

- **WHEN** 同一程序分别指定甲项目和乙项目的 `Assets`，两次使用相同的相对场景路径和不同的输入内容
- **THEN** 每份报告都能核对各自原始请求、实际父根、相对路径和对应内容摘要。相同程序身份可复核，未指定项目的对照能辨认默认来源

#### Scenario: Distinguish root resolution failure from a failed scene open

- **WHEN** 一次采样指定不存在的项目，另一次项目已确认但场景文件缺失
- **THEN** 均返回失败报告。前者保留请求且无已确认根，后者保留已确认根，两者都没有成功打开的场景或合格样本
