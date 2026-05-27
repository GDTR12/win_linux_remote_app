# MaskedRenderer Demo

This Qt 6 demo isolates the local masked rendering portion of the client. It
uses a fake full-screen video frame and a changing remote-window scene instead
of depending on a decoder or server.

## Responsibilities

- `SceneSnapshot` and `VideoFrame` define timestamped server-facing contracts.
- `RenderCoordinator` chooses the most recent scene snapshot that does not
  exceed each frame timestamp before presenting it.
- `RemoteSceneModel` combines authoritative snapshots with local transient
  visual state and exposes the renderer-facing `RemoteWindowModel`.
- `AppSwitcherModel` owns dock-hover and keyboard selection UI state.
- `FakeSceneSource` owns delayed authoritative scene/control updates.
- `FakeVideoSource` continuously produces fake video frames independently of
  scene changes, standing in for a future decoder.
- `MaskedRenderer.qml` crops one virtual-screen frame per remote window,
  composes by z-order, and applies a GPU rounded-corner mask.
- Hit testing is calculated from the same rectangles and corner radii that the
  renderer consumes.
- The fake stream uses the primary screen's full geometry. A local dock or
  taskbar does not reduce the virtual remote display resolution.
- On X11, `PlatformInputRegion` restricts native pointer input to the union of
  visible rounded windows, so transparent host areas pass input through.
- Hovering the detected system dock strip opens a remote-application switcher.
  It polls the global pointer instead of covering the dock's input region, so
  local dock interaction remains available.

The demo intentionally keeps frame production separate from scene control and
rendering. A real decoder can later replace `FakeVideoSource`, while a network
control channel replaces the local control transport, without changing the QML
rendering contract.

## Control Link Demo

The authoritative window scene now comes from a separate local server process.
The local transport is a versioned, length-prefixed JSON protocol over
`QLocalSocket`/`QLocalServer` and covers:

- `hello` with virtual display dimensions.
- timestamped `sceneSnapshot` updates and acknowledged input sequence IDs.
- `pointerEvent` drag begin/move/end requests.
- `setProjectedWindow`, latency, and animation requests.
- `surfaceOffer` for route B: a drag-only unoccluded window surface that a
  future media stream can provide.

The current demo still synthesizes video pixels in the client from received
authoritative geometry. This validates the control/synchronization path before
introducing a real encoded video stream. While the local server is connected,
`FakeVideoSource` advances that synthetic stream; if the server disconnects,
the client freezes on the last frame rather than continuing to invent remote
video.

## Build

Dependencies: Qt 6.2 or newer with `Core`, `Gui`, `Qml`, `Quick`, and
`ShaderTools`, plus CMake.

On Ubuntu 24.04, the development and QML runtime packages used by this demo
can be installed with:

```bash
sudo apt-get install -y qt6-base-dev qt6-declarative-dev qt6-shadertools-dev \
    qml6-module-qtquick qml6-module-qtquick-window qml6-module-qtqml \
    qml6-module-qtqml-models qml6-module-qtqml-workerscript
```

```bash
cmake -S client -B build/client -DCMAKE_BUILD_TYPE=Debug
cmake --build build/client
./build/client/masked_renderer_server_demo
```

In a second terminal:

```bash
./build/client/masked_renderer_demo
```

Move the pointer across a window to exercise rounded-corner hit testing. Drag
any virtual window to move its local predicted visual state immediately while
the authoritative fake server frame follows after a simulated delay. Press
`L` to cycle latency through `90`, `0`, and `45` milliseconds. Window contents
continue updating at about 30 FPS regardless of dragging or scene updates.
The demo starts with automatic remote-window position movement paused; press
Space to start or stop that movement while video contents continue playing.

Move the pointer onto the dock edge shown in the status label to open the
switcher. Click an application card to hide or restore its remote window.
While the remote client is active, `Ctrl+Tab` opens the switcher and cycles its
selection; use Left/Right, Enter, and Escape to navigate, toggle a window, or
close it. A desktop-wide shortcut is a later platform integration task.

Protocol verification can be run while the demo server is active:

```bash
./build/client/masked_renderer_protocol_smoke
```

It checks snapshot transfer, input sequence acknowledgement, the route B
surface offer, and projected-window visibility requests.
The demo server currently accepts one active client at a time; run the smoke
test and graphical client separately.

## GPU Media Path

Hardware encoding and decoding is the preferred production direction because
full-resolution low-latency screen video should avoid unnecessary CPU encode,
decode, and texture-upload work. The control protocol is deliberately codec
independent: `VideoFrame` can identify a future hardware surface, while
`surfaceOffer` negotiates a drag-only unoccluded stream without requiring one
particular Linux or Windows GPU API.

This environment has visible Intel and NVIDIA display hardware, but the
current validation does not require FFmpeg/VAAPI/NVENC development integration.
That is the next media-layer task after the control link.

The prototype renderer shares one frame texture across all masked window
delegates and rate-limits drag control messages to display cadence while local
prediction remains immediate. `FakeVideoSource` still paints full-screen CPU
images at about 30 FPS; that cost is intentionally not a measurement of the
future hardware-decoded media path.

Pointer pass-through is implemented for X11 in this demo. Wayland needs
compositor-appropriate input-region handling and is not implemented yet.

## Next Integration Steps

1. Replace the fake image provider with decoded video textures.
2. Replace fake snapshot submission with the server control channel.
3. Replace the demo's delayed drag acknowledgements with real input and
   authoritative geometry acknowledgement messages.
4. Add Windows and Wayland input-region implementations alongside the current
   X11 implementation.
