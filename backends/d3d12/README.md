# NovaUI D3D12 Backend (Planned for v0.9)

`NovaUI::Core` is strictly decoupled from Win32 and Direct2D — every frame is emitted as a flat, platform-agnostic `novaui3::RenderCommandList` containing 8 GPU-friendly primitives:

1. `CmdClipPush` / `CmdClipPop`
2. `CmdShadow`
3. `CmdRect` (rounded rect, linear gradient, directional top specular rim, border)
4. `CmdText`
5. `CmdIcon` (built-in SVG key or file path)
6. `CmdImage`
7. `CmdLine`

## Porting Blueprint (`IRenderBackend`)

To integrate NovaUI into a Direct3D 12 game engine (e.g., `D3D12Learn` or `nature-force-rpg`):

1. Implement `novaui3::IRenderBackend`:
   - `MeasureText(...)`: Query your DirectWrite / FreeType glyph atlas metrics.
   - `RenderFrame(const RenderCommandList&, width, height, dpiScale)`: Batch `CmdRect` / `CmdShadow` into an instanced Rounded-Rect SDF vertex/structured buffer, and batch `CmdText` / `CmdIcon` into textured quads rendered in a single UI RenderPass on your D3D12 command list.
2. Forward engine input (`MouseMove`, `MouseDown`, `MouseUp`, `KeyDown`, `TextInput`) directly to `novaui3::UIDocument`.
3. Call `doc.Update(dt)` and `doc.Layout(viewportW, viewportH, &d3d12Backend)` inside your game frame loop.
