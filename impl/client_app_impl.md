# 本地客户端软件

它应当有如下功能（待补充）：
- **解码远程服务端传来的虚拟屏幕的视频流**
- **虚拟屏幕实际大小为本机显示器分辨率**
- **但是显示的窗口是异形的（可显示区域是异形的，以下简称可视窗），由主机被选择的多个窗口叠加所得形状，类似于播放视频，但是有一个蒙版**
- **使用Qt完成，需要兼容windows和linux**
- **捕获鼠标输入，当鼠标浮动到显示的区域时，发送鼠标事件到远程推流的主机**
- **任务栏放置一个client软件图标，当鼠标浮动到该区域时，调用一个浮动窗口显示类似于Shift+Tab的切换视图按钮，用于选择放置在虚拟显示器上的窗口**

待解决的问题：

- **如何获取远程软件的窗口的圆角，这个圆角也可以在可视窗实现吗？**
- **窗口动画如何是实现**：
  - 如何实现鼠标拖动窗口，可视窗也可以实现同步的动画
  - 窗口缩小的动画如何在可视窗实现

## MaskedRenderer 原型结论

当前已实现一个可独立运行的 Qt 6 演示工程，目录为 `client/`。该原型采用一个
覆盖主显示器完整 `geometry()` 的透明宿主窗口，虚拟显示器分辨率不扣除本机
dock 或任务栏占用区域。

已验证功能：

- 从完整虚拟屏幕帧按远端窗口矩形裁剪多个窗口画面。
- 使用 Qt Quick `ShaderEffect` 在 GPU 中进行圆角 alpha mask 合成。
- 按 z-order 显示重叠窗口，并使用相同圆角区域做鼠标命中测试。
- X11 下通过 XFixes `ShapeInput` 将宿主窗口输入区域限制到可见窗口和选择器
  面板，mask 外区域可继续操作本地应用。
- 检测系统 dock 占用边缘，悬浮时弹出远端应用选择器；点击卡片可模拟选择
  应用是否投放到虚拟屏幕。
- 客户端活动时支持 `Ctrl+Tab`、方向键、`Enter`、`Escape` 操作选择器。

## 模块边界

渲染端不直接依赖服务端协议或解码实现，核心数据流如下：

```text
VideoDecoder / FakeFrameProvider
        -> VideoFrame(frameId, presentationTimeUs, virtualScreenSize)

ControlChannel / FakeSceneSource
        -> SceneSnapshot(revision, presentationTimeUs, windows[])

VideoFrame + SceneSnapshot
        -> RenderCoordinator
        -> RemoteSceneModel
        -> RemoteWindowModel (renderer-facing display list)
        -> MaskedRenderer.qml
```

模块职责：

- `SceneSnapshot`：服务端权威窗口几何、可见状态、层级及 shape 信息。
- `VideoFrame`：解码视频帧的帧号、显示时间与虚拟屏幕尺寸契约。
- `RenderCoordinator`：呈现视频帧时，选取时间戳不晚于该帧且最近的场景快照，
  防止最新视频帧与最新窗口坐标错误组合。
- `RemoteSceneModel`：持有权威场景，并将本地瞬态视觉覆盖合并为渲染列表。
- `TransientVisualState`：仅描述客户端即时表现，例如拖动预测位置；不得写回为
  服务端真实窗口状态。
- `AppSwitcherModel`：持有选择器显示、选中与快捷键状态，不承担视频或渲染职责。
- `PlatformInputRegion`：处理原生窗口输入区域；当前 Linux 原型实现 X11 路径。

## 控制链路协议

已加入独立的 `masked_renderer_server_demo` 与本地控制通道验证程序。客户端不再
本地生成权威窗口几何，而是使用 `QLocalSocket` 接收服务端进程发送的版本化消息。
消息目前使用四字节长度前缀加 JSON payload，便于调试和演进。

已定义的消息包括：

```text
hello(virtualScreenSize)
sceneSnapshot(revision, acknowledgedInputSequenceId, presentationTimeUs, windows[])
pointerEvent(sequenceId, dragBegin|dragMove|dragEnd, windowId, targetTopLeft)
setProjectedWindow(windowId, projected)
setSimulatedLatency(latencyMs)
setAnimationRunning(running)
surfaceOffer(windowId, streamId, codec, purpose, hardwarePreferred)
```

拖动事件通过 `sequenceId` 处理过期确认。服务端返回的
`acknowledgedInputSequenceId` 达到客户端最后一个拖动请求后，客户端才能清除
`TransientVisualState`。

路线 B 的扩展点为 `surfaceOffer`：用户开始拖动窗口时，服务端可提供该窗口的
无遮挡临时表面流，避免从被遮挡的整屏视频裁剪出残缺内容。当前测试只验证了
表面 offer 的控制消息，尚未传输额外媒体帧。

## GPU 编解码决策

生产版本应优先支持 GPU 编解码与 GPU 纹理合成。完整屏幕低延迟串流若使用 CPU
编解码并频繁将图像上传 GPU，容易在高分辨率/高刷新率条件下消耗不必要的延迟
和 CPU 预算。

当前阶段不直接绑定 NVENC、VAAPI、QSV 或 Windows 硬件 API，原因是：

- 场景同步、输入确认与路线 B 表面协商不依赖具体 codec。
- 不同 Windows/Linux 主机可用的硬件路径不同。
- `VideoFrame` 已预留 CPU 图像与硬件表面两种存储语义，后续可替换媒体后端，
  而不改变 `RemoteSceneModel`、`RenderCoordinator` 与 `MaskedRenderer` 接口。

下一媒体层验证应实现：

1. 服务端发送真实的整屏编码帧，首选可用硬件编码路径。
2. 客户端硬解输出直接或尽量少拷贝地进入 Qt 渲染纹理。
3. 拖动发生时根据 `surfaceOffer` 建立无遮挡窗口辅助流。
4. 记录捕获、编码、传输、解码、呈现各阶段时间戳与端到端延迟。

## 拖动延迟验证

原型不再将假视频窗口和 mask 同时立即移动，而是模拟真实链路：

```text
本地鼠标移动
  -> TransientVisualState 立即移动显示位置
  -> MaskedRenderer 仍从当前权威帧裁剪窗口内容，在预测位置绘制
  -> FakeVideoSource 按固定帧率继续提交视频帧，与拖动事件独立
  -> FakeSceneSource 延迟提交新的权威 SceneSnapshot
  -> RemoteSceneModel 在服务端确认追上后结束瞬态覆盖
```

演示中按 `L` 可循环切换 `90 ms`、`0 ms`、`45 ms` 的模拟确认延迟，用于观察
拖动跟手程度与画面追赶效果。正式实现中该延迟由输入上行、远端窗口处理、捕获、
编码、网络和解码链路共同产生。

`FakeVideoSource` 在未拖动时也按约 30 FPS 持续更新窗口内部内容，从而验证视频
与窗口场景元数据互相独立。默认只暂停服务端自动改变窗口位置；按 `Space` 可切换
该位置移动。渲染器对全部蒙版窗口复用同一帧纹理，拖动预测每次鼠标更新都本地
呈现，而控制消息按约 60 Hz 合并并在松手时提交最终位置。真实媒体路径仍应改为
硬件解码纹理，避免把 CPU 生成和上传假帧的开销误当成蒙版拖动延迟。

由于演示尚未传输真实视频像素，`FakeVideoSource` 的图像是在客户端合成的；但其
播放生命周期由本地服务端连接约束。服务端断开后停止产生新帧并保留最后一帧，
以模拟媒体流中断后的冻结画面，而不是继续伪造远端内容变化。

## 选择器语义

当前卡片点击会模拟服务端接受“显示/隐藏此远端窗口”的结果。正式协议中，选择器
应发送“将应用投放到虚拟显示器/从虚拟显示器移除”的请求，再由服务端回传
`SceneSnapshot` 确认，客户端不应仅凭本地按钮状态修改权威场景。

当前 `Ctrl+Tab` 为应用内快捷键。全局快捷键会与本地及远端应用快捷键产生冲突，
正式版本应提供可配置键位，并在 Windows/X11 平台适配层注册。

## 尚未实现

- 真实视频解码纹理接入与网络场景控制通道。
- 服务端窗口 shape、圆角与 z-order 的采集协议。
- Windows 原生输入穿透与系统托盘实现。
- Wayland 输入区域、dock 触发与窗口捕获适配；Linux MVP 目前以 X11 为目标。
- 最小化/恢复缩放动画及真实拖动输入确认协议。
- 当被拖窗口在整屏视频中已被更高层窗口遮挡时，从整屏帧裁剪无法还原完整窗口
  内容；完整体验需要服务端发送独立窗口表面或专用拖动缓存。
