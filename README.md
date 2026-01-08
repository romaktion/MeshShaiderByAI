# Mesh Shader Font Rendering Demo

A minimal DirectX 12 demonstration of font/vector rendering using Mesh Shaders, based on the GPUOpen article: ["Mesh shaders: font and vector art rendering with mesh shaders"](https://gpuopen.com/learn/mesh_shaders/mesh_shaders-font_and_vector_art_rendering_with_mesh_shaders/).

This educational demo shows how to generate vector glyphs entirely on the GPU using Mesh Shaders, without any vertex or index buffers.

![Demo Preview](demo.png)

## Features

- ✅ Native DirectX 12 Mesh Shaders (SM 6.5)
- ✅ GPU-side geometry generation
- ✅ No vertex/index buffers
- ✅ No geometry shaders
- ✅ Simple vector glyph rendering
- ✅ Minimal, readable code (~600 lines total)

## Requirements

### Hardware
- **GPU**: DirectX 12 Ultimate compatible
  - NVIDIA: RTX 20 series or newer (Turing+)
  - AMD: RX 6000 series or newer (RDNA2+)
  - Intel: Arc series (Alchemist+)

### Software
- Windows 10 (version 1909+) or Windows 11
- Visual Studio 2019/2022 with C++ Desktop Development
- CMake 3.20 or newer
- Windows SDK 10.0.19041.0 or newer

### Required DLLs (see Runtime Dependencies below)
- `dxcompiler.dll` - DirectX Shader Compiler
- `dxil.dll` - DXIL signing library

## How It Works

### Mesh Shader Pipeline

Traditional graphics pipelines use:
```
Vertex Shader → Geometry Shader (optional) → Rasterizer → Pixel Shader
```

This demo uses the modern Mesh Shader pipeline:
```
Mesh Shader → Rasterizer → Pixel Shader
```

### Key Concepts

1. **No Input Buffers**: The mesh shader doesn't read from vertex/index buffers
2. **GPU Generation**: All geometry is created programmatically in the shader
3. **DispatchMesh**: Instead of draw calls, we dispatch thread groups
4. **Per-Letter Groups**: Each thread group generates one letter

### Architecture

#### Main Components

- **`main.cpp`**: Win32 window creation and main loop
- **`D3D12Context.cpp/h`**: DirectX 12 initialization and rendering
- **`MeshShader.hlsl`**: Generates glyph geometry on GPU
- **`PixelShader.hlsl`**: Simple color output

#### Rendering Flow

```cpp
// CPU side
DispatchMesh(5, 1, 1);  // 5 thread groups = 5 letters ("HELLO")

// GPU side - Mesh Shader
[numthreads(32, 1, 1)]
void main(uint gid : SV_GroupID, ...)
{
    // Each group generates one letter
    if (gid == 0) GenerateH();
    if (gid == 1) GenerateE();
    // ... etc
}
```

### Glyph Generation

Each letter is composed of simple rectangles:

```hlsl
// Example: Letter "H"
AddRect(x, y, w, h);      // Left vertical bar
AddRect(x, y, w, h);      // Right vertical bar  
AddRect(x, y, w, h);      // Horizontal middle bar
```

The `AddRect` function:
1. Creates 4 vertices (corners)
2. Outputs 2 triangles (6 indices)
3. Sets positions in normalized screen space (-1 to 1)

## Build Instructions

### 1. Clone/Download

```bash
cd C:\Users\YourName\Projects
git clone <repository-url>
cd MeshShaderFontDemo
```

### 2. Generate Project Files

```bash
mkdir build
cd build
cmake .. -G "Visual Studio 17 2022"
```

Or for Visual Studio 2019:
```bash
cmake .. -G "Visual Studio 16 2019"
```

### 3. Build

**Option A: Command Line**
```bash
cmake --build . --config Release
```

**Option B: Visual Studio**
- Open `build/MeshShaderFontDemo.sln`
- Set configuration to `Release` or `Debug`
- Build → Build Solution (Ctrl+Shift+B)

### 4. Runtime Dependencies

⚠️ **IMPORTANT**: The executable requires DXC runtime files.

Download from: [DirectX Shader Compiler Releases](https://github.com/microsoft/DirectXShaderCompiler/releases)

Extract and copy these DLLs to the same directory as `MeshShaderFontDemo.exe`:
- `dxcompiler.dll`
- `dxil.dll`

**Directory structure:**
```
build/
  Release/
    MeshShaderFontDemo.exe
    dxcompiler.dll          ← Copy here
    dxil.dll                ← Copy here
    shaders/
      MeshShader.hlsl
      PixelShader.hlsl
```

### 5. Run

```bash
cd build/Release
MeshShaderFontDemo.exe
```

Or double-click the executable.

Press **ESC** to exit.

## Code Overview

### Initialization (`D3D12Context::Initialize`)

```cpp
1. Create D3D12 device
2. Check mesh shader support (D3D12_FEATURE_D3D12_OPTIONS7)
3. Create command queue, allocators, command list
4. Create swap chain
5. Create render target views
6. Create fence for synchronization
7. Compile shaders with DXC
8. Create pipeline state (mesh + pixel shaders)
```

### Render Loop (`D3D12Context::Render`)

```cpp
1. Wait for previous frame fence
2. Reset command allocator and list
3. Transition render target to RENDER_TARGET state
4. Clear render target
5. Set viewport, scissor, pipeline state
6. DispatchMesh(5, 1, 1)  // 5 letters
7. Transition to PRESENT state
8. Execute command list
9. Present swap chain
10. Signal fence
```

### Mesh Shader (`MeshShader.hlsl`)

```hlsl
[outputtopology("triangle")]
[numthreads(32, 1, 1)]
void main(
    uint gid : SV_GroupID,
    out vertices Vertex verts[MAX_VERTICES],
    out indices uint3 tris[MAX_PRIMITIVES])
{
    // Generate geometry for letter based on group ID
    if (gid == 0) GenerateH(verts, tris);
    if (gid == 1) GenerateE(verts, tris);
    // ...
    
    SetMeshOutputCounts(vertexCount, triangleCount);
}
```

## Troubleshooting

### "Mesh Shaders are not supported"
- **Cause**: GPU doesn't support mesh shaders
- **Solution**: Upgrade to RTX 20+, RX 6000+, or Arc GPU

### "dxcompiler.dll not found"
- **Cause**: DXC runtime not in executable directory
- **Solution**: Copy `dxcompiler.dll` and `dxil.dll` next to `.exe`

### "Failed to create DXC library instance" or "Failed to create DXC compiler instance"
- **Cause**: Incompatible or missing DXC DLL files
- **Solution**: 
  - Ensure **both** `dxcompiler.dll` AND `dxil.dll` are present
  - Download the latest release from https://github.com/microsoft/DirectXShaderCompiler/releases
  - Look for "dxc_*.zip" in the Assets section
  - Make sure DLLs match your architecture (x64)

### "Failed to compile shader"
- **Cause**: Shader files not found or syntax error
- **Solution**: Ensure `shaders/` folder is next to executable

### Black Screen
- **Cause**: Mesh shader not outputting geometry
- **Solution**: Check shader code, ensure `SetMeshOutputCounts` is called

### Crash on Startup
- **Cause**: DirectX 12 initialization failed
- **Solution**: 
  - Update GPU drivers
  - Enable Developer Mode in Windows Settings
  - Check Windows SDK version

## Customization

### Change Text

Edit `D3D12Context::Render()`:
```cpp
// Change from 5 to N letters
m_commandList->DispatchMesh(N, 1, 1);
```

Edit `MeshShader.hlsl`:
```hlsl
// Add more letter cases
if (letterIndex == 5) GenerateSpace();
if (letterIndex == 6) GenerateD();
// ...
```

### Change Colors

Edit `MeshShader.hlsl`:
```hlsl
verts[i].color = float4(1.0f, 0.5f, 0.2f, 1.0f);  // Orange text
```

Or edit `PixelShader.hlsl` for per-pixel effects.

### Change Layout

Edit spacing in `MeshShader.hlsl`:
```hlsl
const float letterSpacing = 0.5f;  // Wider spacing
const float startX = -0.9f;        // Start further left
const float letterScale = 0.3f;    // Larger letters
```

### Add More Letters

Implement new letter functions:
```hlsl
void GenerateA(inout Vertex verts[MAX_VERTICES], ...) {
    AddRect(...);  // Left diagonal
    AddRect(...);  // Right diagonal
    AddRect(...);  // Middle bar
}
```

## Technical Details

### Mesh Shader Limits

```hlsl
#define MAX_VERTICES 64      // Max vertices per mesh shader invocation
#define MAX_PRIMITIVES 32    // Max triangles per mesh shader invocation
```

Current usage per letter: ~12-16 vertices, 6-8 triangles

### Performance Notes

- This demo prioritizes **simplicity over performance**
- For production use, consider:
  - Batching multiple letters per thread group
  - Using instancing for repeated glyphs
  - Culling off-screen geometry
  - LOD for small text

### Why Mesh Shaders for Fonts?

**Advantages:**
- No CPU→GPU vertex data transfer
- Dynamic LOD generation
- Efficient for vector content
- Reduces draw call overhead

**Traditional Approach Problems:**
- Requires pre-tessellated glyphs
- Fixed LOD
- Large vertex buffers
- Complex atlas management

## References

- [GPUOpen: Mesh Shaders - Font and Vector Art Rendering](https://gpuopen.com/learn/mesh_shaders/mesh_shaders-font_and_vector_art_rendering_with_mesh_shaders/)
- [Microsoft: Mesh Shaders Specification](https://microsoft.github.io/DirectX-Specs/d3d/MeshShader.html)
- [DirectX Shader Compiler (DXC)](https://github.com/microsoft/DirectXShaderCompiler)

## License

This is educational sample code. Feel free to use and modify.

## Author

Created as a minimal demonstration of DirectX 12 Mesh Shaders for font rendering.

---

**Questions?** Check the GPUOpen article or DirectX documentation.

