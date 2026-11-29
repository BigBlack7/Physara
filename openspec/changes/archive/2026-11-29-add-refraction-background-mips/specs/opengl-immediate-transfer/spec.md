# OpenGL Immediate Transfer Delta

## MODIFIED Requirements

### Requirement: Generate only the selected color mip chain

已交付 profile 中，mip 生成 SHALL 在拥有当前 context 的 Graphics 即时录制内，以已定义的选定基础 mip 为输入，顺序生成同一范围内的下级 mip。每个选中二维层或 cube 面 SHALL 独立过滤。原基础 mip、未选 mip/层和纹理视图解释 SHALL 保持。颜色过滤 SHALL 在线性值上执行，sRGB 存储按其约定解码和编码。有效的一层 mip 范围 SHALL 为无写入的操作。范围、用途、格式或样本不受支持的请求 SHALL 在修改前明确失败。

GraphManaged 首个 mip 生成 profile SHALL 支持已具备实际过滤及颜色附件能力的单样本 RGBA16F Texture2D。在多级请求发出前，基础级须已按本阶段的颜色 `CopySource` 取得权限，所选后续级须完整取得本阶段的颜色 `CopyDestination` 权限，状态与精确范围均须匹配。原生命令 SHALL 逐级过滤并登记实际访问，完成后允许合法后继采样。Automatic 和 Explicit 的格式、选层与权限合同继续适用。

#### Scenario: Generate from an offset mip on one cube face
- **WHEN** 选中的基础 mip 有可判定的非均匀颜色，前后 mip 或相邻 cube 面含不同哨兵
- **THEN** 目标层的各 mip 具有按前一级过滤得到的值和尺寸，基础 mip 与选择之外的哨兵保持，后继采样可见新 mip

#### Scenario: Interpret encoded color at the filtering boundary
- **WHEN** 在受支持的 sRGB 子资源上生成较低一级 mip
- **THEN** 新 mip 的编码表示线性空间的过滤结果，既有采样继续按 sRGB 解释，普通 copy 和 staging 保留该编码

#### Scenario: Require the committed range for graph-managed mip generation
- **WHEN** 同一支持的 RGBA16F 二维纹理以已初始化的基础级请求生成后续级，先提供相符的图授权，再在独立录制的对照中省略一个实际目的 mip 的授权
- **THEN** 合法调用的各级通过采样获得线性过滤值。缺少授权时生成在首次过滤前失败，拒绝调用不改写已存在的目标哨兵

### Requirement: Synchronize transfer with the real producer and consumer domains

普通资源的 clear、copy、mip、resolve 和 staging 复制 SHALL 在其实际范围使用对应读写用途，并把依赖交给同一 RHI 发射权威。Automatic 推导用途，Explicit 消费已提交用途。GraphManaged 中允许的复制及颜色 mip 生成 SHALL 消费当前阶段已准备的精确权限。transfer 消费 Shader 写入 SHALL 满足其实际域的可见性。后继重叠 Shader 写 SHALL 满足先前传输读写的执行次序。已同步过的采样或其它域、相同抽象状态及原生缓存命中 SHALL 不替代该依赖。偏移部分写入 SHALL 保留未覆写区间的访问事实。

传输使用的 pack/unpack、附件、scissor、颜色编码等原生状态 SHALL 与后续 Draw、Dispatch 和上传所依赖的状态一致。合法即时命令在 recording 发出一次，Execute 接受提交并跟踪完成。

#### Scenario: Observe real mixed consumers of the same shader write
- **WHEN** 一次 Compute 产生已知 image 与 Buffer，Draw 先对选中纹理层采样，后续 transfer 继续复制源结果及 Buffer 区间，再对重叠区间发出 Shader 写
- **THEN** 采样、传输和后继结果按声明顺序观察对应版本，实际依赖按消费域和范围发出，读取发生在其应观察的覆写前

#### Scenario: Resume ordinary draw and upload after transfer
- **WHEN** 一次录制把受限制区域的 Draw、staging pack/unpack 或 mip/resolve 与后续合法 Draw 和上传交错
- **THEN** 后续使用获得正确状态、数据和范围，传输选择与图形缓存的前次命中互不改变实发结果
