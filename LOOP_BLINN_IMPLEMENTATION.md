# Loop-Blinn Implementation Guide

## What Changed from Vector Expansion to Loop-Blinn

### Previous Implementation (Vector Expansion)
- Glyphs as line segments
- Mesh shader expands segments to quads
- Uniform stroke width
- **Simple but not Loop-Blinn**

### Current Implementation (Loop-Blinn)
- Glyphs as triangle meshes with curve data
- Per-primitive attributes (SOLID/CONVEX/CONCAVE)
- Pixel shader evaluates Bézier curves
- **Matches GPUOpen article exactly**

---

## Key Concepts from the Article

### 1. Per-Primitive Attributes

**What**: Each triangle carries custom data to the pixel shader

**Why Important**: Before mesh shaders, this required workarounds (texture lookups, etc.)

**How It Works**:
```hlsl
// Mesh Shader outputs per-primitive data
out primitives PrimOut outputPrimAttr[MAX_PRIMITIVES]

// Pixel Shader receives it automatically
uint triangleType : BLENDINDICES0;
```

### 2. Triangle Types

**SOLID (0)**:
- Regular filled triangles
- No curve evaluation
- Always rendered

**CONVEX (1)**:
- Outer curves (bulges)
- f(u,v) = u² - v
- Discard where f(u,v) > 0 (outside curve)
- Example: Outer edge of 'O'

**CONCAVE (2)**:
- Inner curves (holes)
- f(u,v) = u² - v
- Discard where f(u,v) < 0 (inside curve)
- Example: Inner hole of 'O'

### 3. Barycentric Coordinates

**Automatic with Mesh Shaders**:
```hlsl
float3 bary : SV_BARYCENTRICS;
```

**Mapping to UV**:
```hlsl
// Triangle vertices map to curve parameter space:
// v0: (u=0, v=0) - curve start
// v1: (u=0.5, v=0) - control point
// v2: (u=1, v=1) - curve end

float u = bary.x * 0.0 + bary.y * 0.5 + bary.z * 1.0;
float v = bary.x * 0.0 + bary.y * 0.0 + bary.z * 1.0;
```

### 4. Implicit Curve Evaluation

**Quadratic Bézier in Parametric Form**:
```
f(t) = (1-t)² · a + 2(1-t)t · c + t² · b
```

**Converted to Implicit Form**:
```
f(u,v) = u² - v
```

**Per-Pixel Evaluation**:
```hlsl
float curveValue = uv.x * uv.x - uv.y;

if (triangleType == CONVEX && curveValue > 0.0)
    discard;  // Outside the curve
```

---

## Implementation Architecture

### Data Flow

```
Glyph Data (hardcoded in shader)
    ↓
Mesh Shader:
  • Outputs vertices
  • Outputs triangle indices
  • Outputs per-primitive attributes (triangle types)
    ↓
Rasterizer:
  • Interpolates barycentric coordinates
    ↓
Pixel Shader:
  • Receives triangle type
  • Computes UV from barycentrics
  • Evaluates f(u,v) = u² - v
  • Discards pixels based on type and curve value
    ↓
Framebuffer: Smooth, resolution-independent glyphs!
```

### Mesh Shader Structure

```hlsl
struct PrimOut {
    uint triangleType : BLENDINDICES0;
};

[NumThreads(128, 1, 1)]
[OutputTopology("triangle")]
void main(
    uint tid : SV_GroupThreadID,
    uint gid : SV_GroupID,
    out indices uint3 outputTriangles[MAX_PRIMITIVES],
    out vertices VertOut outputVertices[MAX_VERTICES],
    out primitives PrimOut outputPrimAttr[MAX_PRIMITIVES])  // ← KEY!
{
    Glyph g = GetGlyph(gid);
    SetMeshOutputCounts(g.vertexCount, g.triangleCount);
    
    if (tid < g.triangleCount) {
        outputTriangles[tid] = g.indices[tid];
        outputPrimAttr[tid].triangleType = g.primitiveTypes[tid];  // ← KEY!
    }
    
    if (tid < g.vertexCount) {
        outputVertices[tid].position = Transform(g.vertices[tid]);
    }
}
```

### Pixel Shader Structure

```hlsl
struct PixelIn {
    float4 position : SV_POSITION;
    float3 bary : SV_BARYCENTRICS;      // ← Automatic
    uint triangleType : BLENDINDICES0;   // ← From per-primitive
};

float4 main(PixelIn input) : SV_TARGET
{
    if (input.triangleType == CONVEX || input.triangleType == CONCAVE)
    {
        float2 uv = computeUV(input.bary);
        float f = uv.x * uv.x - uv.y;
        
        if ((input.triangleType == CONVEX && f > 0.0) ||
            (input.triangleType == CONCAVE && f < 0.0))
        {
            discard;
        }
    }
    
    return float4(1, 1, 1, 1);
}
```

---

## Letter 'O' Detailed Example

### Geometry Structure

```
Outer Ring (CONVEX curves):
  • 4 quadratic curve triangles
  • Each covers one quarter of outer edge
  • Discard exterior pixels

Inner Ring (CONCAVE curves):
  • 4 quadratic curve triangles
  • Each covers one quarter of inner edge
  • Discard interior pixels (creates hole)

Fill (SOLID):
  • 4 triangles connecting outer/inner rings
  • All pixels rendered
```

### Vertex Layout

```
Outer vertices: 0-7
Inner vertices: 8-15

Triangles:
  CONVEX:  {0,1,2}, {2,3,4}, {4,5,6}, {6,7,0}
  CONCAVE: {8,9,10}, {10,11,12}, {12,13,14}, {14,15,8}
  SOLID:   {0,2,8}, {2,10,8}, {2,4,10}, {4,12,10}
```

### Pixel Evaluation

For a pixel in the top-right quadrant of 'O':

1. **Outer CONVEX triangle**: f(u,v) evaluated
   - Inside curve: f < 0, keep pixel ✓
   - Outside curve: f > 0, discard ✗

2. **Inner CONCAVE triangle**: f(u,v) evaluated
   - Outside curve (in filled area): f > 0, keep pixel ✓
   - Inside curve (hole): f < 0, discard ✗

Result: Smooth 'O' with hole!

---

## Why Mesh Shaders Are Essential

### Problem with Traditional Pipelines

**Per-Vertex Attributes Only**:
```glsl
// Vertex shader output
out float3 vertexData;  // ✓ Easy

// Per-primitive? Need workarounds:
// - Texture lookups (slow, complex)
// - Flat interpolation tricks (limited)
// - Instance ID hacks (messy)
```

**Mesh Shaders Solution**:
```hlsl
// Native per-primitive output!
out primitives PrimOut outputPrimAttr[MAX_PRIMITIVES];  // ✓ Clean & Fast
```

### Performance Comparison

**Traditional (Vertex Shader + Per-Vertex Attributes)**:
- Need 3x data (one per vertex)
- Interpolation overhead
- Workarounds for primitive data

**Mesh Shader (Per-Primitive Attributes)**:
- 1x data per triangle
- Direct access in pixel shader
- No workarounds needed

---

## Mathematical Derivation

### From Bézier to Implicit

**Parametric Quadratic Bézier**:
```
P(t) = (1-t)² · a + 2(1-t)t · c + t² · b
```

**Key Insight**: For Loop-Blinn, we map:
- Vertex 0 → (u=0, v=0)
- Vertex 1 (control) → (u=0.5, v=0)
- Vertex 2 → (u=1, v=1)

**Implicit Form**:
```
f(u,v) = u² - v
```

**Curve Definition**:
- On curve: f(u,v) = 0
- Interior: f(u,v) < 0 (for CONVEX)
- Exterior: f(u,v) > 0 (for CONVEX)

For CONCAVE, the interior/exterior are flipped!

---

## Adding Anti-Aliasing

From the article:
```hlsl
struct PixelIn {
    float4 position : SV_POSITION;
    sample float3 bary : SV_BARYCENTRICS;  // ← Add 'sample' keyword
    uint triangleType : BLENDINDICES0;
};
```

Then enable MSAA in the swap chain!

---

## To Use This Implementation

### 1. Copy Updated Shaders
```cmd
copy C:\Users\romak\RiderProjects\Solution1\build\Release\shaders\MeshShader.hlsl C:\Users\xeon3\Desktop\Release\shaders\
copy C:\Users\romak\RiderProjects\Solution1\build\Release\shaders\PixelShader.hlsl C:\Users\xeon3\Desktop\Release\shaders\
```

### 2. Pre-Compile
```cmd
cd C:\Users\xeon3\Desktop\Release
dxc.exe -T ms_6_5 -E main shaders\MeshShader.hlsl -Fo shaders\MeshShader.cso
dxc.exe -T ps_6_5 -E main shaders\PixelShader.hlsl -Fo shaders\PixelShader.cso
```

### 3. Run
```cmd
MeshShaderFontDemo.exe
```

**Expected**: "HELLO" with smooth curves on 'O'!

---

## Summary

✅ **Per-primitive attributes** - Core mesh shader feature  
✅ **Loop-Blinn rendering** - Quadratic Bézier evaluation  
✅ **Barycentric coordinates** - Automatic UV mapping  
✅ **Implicit curve evaluation** - f(u,v) = u² - v  
✅ **Resolution independent** - No tessellation needed  
✅ **Matches GPUOpen article** - Exact implementation  

**This is the Loop-Blinn technique as described in the article!** 🎉

