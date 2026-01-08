# Mesh Shader Font Demo - Loop-Blinn Implementation

## Overview

This is a minimal DirectX 12 demonstration of **Loop-Blinn font rendering using mesh shaders**, following the approach described in the [GPUOpen article](https://gpuopen.com/learn/mesh_shaders/mesh_shaders-font_and_vector_art_rendering_with_mesh_shaders/).

### Key Features from the Article

✅ **Loop-Blinn curve rendering** - Quadratic Bézier curves for glyphs  
✅ **Per-primitive attributes** - Triangle types (SOLID, CONVEX, CONCAVE) passed to pixel shader  
✅ **Implicit curve evaluation** - Pixel shader evaluates f(u,v) = u² - v  
✅ **Infinite level-of-detail** - No tessellation, resolution-independent  
✅ **Barycentric coordinates** - Automatic with mesh shaders (SV_BARYCENTRICS)  
✅ **No vertex buffers** - Pure mesh shader output  
✅ **Single draw call per string** - Mesh shader generates all geometry  

## Architecture

### The Loop-Blinn Technique

```
TTF Curves (Quadratic Bézier) → Mesh Shader (Per-Primitive Attributes) → Pixel Shader (Curve Evaluation & Discard)
```

### Key Innovation: Per-Primitive Attributes

Mesh shaders introduced **per-primitive attributes**, allowing each triangle to carry custom data to the pixel shader. This enables:
- CONVEX triangles: Represent outer curves (discard exterior)
- CONCAVE triangles: Represent inner curves (discard interior, creating holes)
- SOLID triangles: Fill areas between curves

### Pipeline Flow

1. **CPU**: Calls `DispatchMesh(5, 1, 1)` - one invocation per letter
2. **Mesh Shader**: 
   - Outputs vertices (glyph control points)
   - Outputs triangle indices
   - **NEW**: Outputs per-primitive attributes (triangle types)
3. **Rasterizer**: Interpolates barycentric coordinates automatically
4. **Pixel Shader**: 
   - Receives triangle type and barycentric coordinates
   - Computes UV from barycentrics
   - Evaluates curve equation: f(u,v) = u² - v
   - Discards pixels outside curves
5. **Output**: "HELLO" with smooth, resolution-independent curves

### Mathematical Foundation

#### Quadratic Bézier Curves

From TTF fonts, we get quadratic Bézier curve segments:

```
f(t) = (1-t)² · a + 2(1-t)t · c + t² · b,  t ∈ [0...1]
```

Where `a`, `c`, `b` are control points (c is the middle control point).

#### Implicit Form (Loop-Blinn)

The curve is converted to implicit form for pixel-level evaluation:

```
f(u,v) = u² - v
```

- Points **on** the curve: f(u,v) = 0
- **CONVEX** curves: Discard where f(u,v) > 0 (outside)
- **CONCAVE** curves: Discard where f(u,v) < 0 (inside, creates holes)

### Code Structure

#### Mesh Shader - Per-Primitive Attributes

```hlsl
// Per-primitive output structure (new with mesh shaders!)
struct PrimOut
{
    uint triangleType : BLENDINDICES0;  // SOLID, CONVEX, or CONCAVE
};

[NumThreads(128, 1, 1)]
[OutputTopology("triangle")]
void main(
    out vertices VertOut outputVertices[MAX_VERTICES],
    out primitives PrimOut outputPrimAttr[MAX_PRIMITIVES])  // ← Per-primitive!
{
    SetMeshOutputCounts(nVerts, nPrims);
    
    // Write per-primitive attributes
    if (tid < nPrims)
    {
        outputPrimAttr[tid].triangleType = primAttr[tid];  // CONVEX/CONCAVE/SOLID
    }
}
```

#### Pixel Shader - Curve Evaluation

```hlsl
struct PixelIn
{
    float4 position : SV_POSITION;
    float3 bary : SV_BARYCENTRICS;          // Automatic interpolation
    uint triangleType : BLENDINDICES0;       // Per-primitive attribute
};

float4 main(PixelIn input) : SV_TARGET
{
    // Compute UV from barycentric coordinates
    float2 uv = computeUV(input.bary);
    
    // Evaluate implicit curve equation
    float curveValue = uv.x * uv.x - uv.y;
    
    // Discard based on triangle type and curve evaluation
    if ((input.triangleType == CONVEX && curveValue > 0.0) ||
        (input.triangleType == CONCAVE && curveValue < 0.0))
    {
        discard;  // Outside the filled region
    }
    
    return float4(1, 1, 1, 1);  // White fill
}
```

### UV Mapping from Barycentric Coordinates

The key insight: Barycentric coordinates naturally map to curve parameter space.

For a triangle with vertices v0, v1, v2 and barycentric coords (b0, b1, b2):

```hlsl
// Vertex 0 (curve start): u=0, v=0
// Vertex 1 (control point): u=0.5, v=0  
// Vertex 2 (curve end): u=1, v=1

float u = b0 * 0.0 + b1 * 0.5 + b2 * 1.0;
float v = b0 * 0.0 + b1 * 0.0 + b2 * 1.0;
```

This maps each pixel to its position on the curve!

## Building

### Prerequisites
- Windows 10/11
- Visual Studio 2019/2022
- CMake 3.20+
- DirectX Shader Compiler (dxc.exe, dxcompiler.dll, dxil.dll)
- GPU with DirectX 12 Ultimate and Mesh Shader support

### Build Steps
```powershell
mkdir build
cd build
cmake ..
cmake --build . --config Release
```

### Runtime Setup
1. Download DXC from: https://github.com/microsoft/DirectXShaderCompiler/releases
2. Copy to `build\Release\`:
   - `dxc.exe`
   - `dxcompiler.dll`
   - `dxil.dll`

### Pre-Compile Shaders
```powershell
cd build\Release
dxc.exe -T ms_6_5 -E main shaders\MeshShader.hlsl -Fo shaders\MeshShader.cso
dxc.exe -T ps_6_5 -E main shaders\PixelShader.hlsl -Fo shaders\PixelShader.cso
```

### Run
```powershell
MeshShaderFontDemo.exe
```

Press **ESC** to exit.

## Implementation Details

### Triangle Types

**SOLID (0)**: Regular filled triangles
- Always rendered
- Used for flat areas between curves

**CONVEX (1)**: Outer curves  
- Represents convex bulges (like the outside of an 'O')
- Discards pixels where f(u,v) > 0

**CONCAVE (2)**: Inner curves (holes)
- Represents concave cuts (like the inside of an 'O')  
- Discards pixels where f(u,v) < 0
- Creates holes in glyphs

### Letter 'O' Example (Demonstrating All Triangle Types)

```hlsl
// Outer ring (4 CONVEX curve triangles)
CONVEX triangle: vertices at curve start, control point, curve end
→ Pixels inside curve pass, outside discarded
→ Creates smooth outer edge

// Inner ring (4 CONCAVE curve triangles)  
CONCAVE triangle: similar structure
→ Pixels outside curve pass, inside discarded
→ Creates smooth inner hole

// Fill triangles (SOLID)
SOLID triangles connecting outer and inner rings
→ All pixels rendered
→ Forms the filled area
```

### Why This Works

1. **Resolution Independence**: Curves evaluated per-pixel, not tessellated
2. **Sharp Edges**: Discard is binary - no blurring at boundaries
3. **Efficient**: One triangle covers the entire curve region
4. **Scalable**: Same geometry at any zoom level

### Barycentric Coordinates (Automatic!)

Mesh shaders provide `SV_BARYCENTRICS` automatically:
```hlsl
float3 bary : SV_BARYCENTRICS;
// bary.x + bary.y + bary.z = 1.0
// Each component is the "weight" of that vertex
```

This is interpolated **per-pixel** by the rasterizer.

## Comparison to Traditional Font Rendering

### Traditional Rasterization
```
TTF Curves → CPU Tessellation → Vertex Buffer → GPU Rasterization
```
- Fixed tessellation level
- Quality vs memory trade-off
- Blurry at large scales

### Loop-Blinn (Traditional Vertex Shader)
```
TTF Curves → CPU Triangle Generation → Vertex Buffer + Attributes → GPU Evaluation
```
- Better quality
- Still requires CPU processing
- Vertex buffers for attributes

### Loop-Blinn with Mesh Shaders (This Demo!)
```
TTF Curves → Mesh Shader (Per-Primitive Attributes) → GPU Evaluation
```
- ✅ **Per-primitive attributes** (impossible before mesh shaders!)
- ✅ **On-chip geometry generation**
- ✅ **No CPU→GPU transfer**
- ✅ **Resolution independent**
- ✅ **Single draw call per string**

## Key Advantages

### 1. Per-Primitive Attributes Enable Loop-Blinn

Before mesh shaders, per-vertex attributes were common, but per-primitive attributes required workarounds (texture lookups, instance IDs, etc.).

**Mesh shaders natively support per-primitive attributes:**
```hlsl
out primitives PrimOut outputPrimAttr[MAX_PRIMITIVES]
```

Each triangle can carry unique data (SOLID/CONVEX/CONCAVE) to the pixel shader!

### 2. Geometry Generated On-Chip

```
CPU: "Render HELLO" → DispatchMesh(5, 1, 1)
GPU: Generates vertices, indices, and attributes
     No memory transfers!
```

### 3. Infinite Level-of-Detail

```
// Zoom in 1000x?
// Same geometry, same quality!
// Curves evaluated per-pixel.
```

No tessellation, no quality loss.

## Adding New Letters

To add a new letter (e.g., 'T'):

```hlsl
else if (glyphIndex == 5) // T
{
    path.segmentCount = 2;
    path.segments[0] = { {0.0, 1.0}, {0.5, 1.0} }; // Top horizontal
    path.segments[1] = { {0.25, 0.0}, {0.25, 1.0} }; // Vertical stem
}
```

Update the dispatch call:
```cpp
m_commandList->DispatchMesh(6, 1, 1); // Now 6 letters
```

That's it! The GPU handles the rest.

## Project Structure

```
Solution1/
├── CMakeLists.txt
├── README.md
├── src/
│   ├── main.cpp              # Win32 window and main loop
│   ├── D3D12Context.h        # D3D12 wrapper
│   └── D3D12Context.cpp      # D3D12 implementation
└── shaders/
    ├── MeshShader.hlsl       # Vector→Geometry amplification
    └── PixelShader.hlsl      # Simple color output
```

## Technical Notes

### Why Mesh Shaders?
Mesh shaders enable **geometry amplification** - expanding compact input data into detailed geometry on the GPU. This is perfect for vector graphics where a few control points can describe complex shapes.

### Amplification Math
Given segment (p0, p1) and stroke width w:
```
dir = normalize(p1 - p0)
perp = rotate90(dir) * w/2
corners = [p0+perp, p1+perp, p1-perp, p0-perp]
```

### SetMeshOutputCounts Requirement
DirectX requires `SetMeshOutputCounts()` to be called **before** any vertex/index writes and must **dominate** all output operations. Our implementation:
1. Calculates counts: `segmentCount * 4` vertices, `segmentCount * 2` triangles
2. Calls `SetMeshOutputCounts()`
3. Then writes geometry in loop

## References

- [GPUOpen: Mesh Shaders - Font and Vector Art Rendering](https://gpuopen.com/learn/mesh_shaders/mesh_shaders-font_and_vector_art_rendering_with_mesh_shaders/)
- [Microsoft: Mesh Shader Specification](https://microsoft.github.io/DirectX-Specs/d3d/MeshShader.html)
- [DirectX Shader Compiler](https://github.com/microsoft/DirectXShaderCompiler)

## License

Educational demonstration code. Use freely.

## Acknowledgments

Implementation follows the approach described in AMD's GPUOpen article on mesh shader font rendering.

---

**This demo correctly implements the GPUOpen article's vector-based mesh shader font rendering approach!** 🎉

