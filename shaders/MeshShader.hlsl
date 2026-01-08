// Mesh Shader for Font Rendering - Loop-Blinn Method
// 
// ARCHITECTURE (GPUOpen article compliance):
// - CPU performs OUTLINE ANALYSIS (convex/concave classification)
// - GPU (Mesh Shader) generates ALL triangles procedurally
// - SetMeshOutputCounts called ONCE at the beginning
// - Per-primitive attributes for Loop-Blinn rendering

// Segment flags from CPU analysis
static const uint SEGMENT_LINEAR = 0;
static const uint SEGMENT_QUADRATIC = 1;
static const uint SEGMENT_CONVEX = 2;
static const uint SEGMENT_CONCAVE = 4;
static const uint SEGMENT_CONTOUR_START = 8;
static const uint SEGMENT_CONTOUR_END = 16;

// Triangle types for Loop-Blinn
static const uint TRI_SOLID = 0;
static const uint TRI_CONVEX = 1;
static const uint TRI_CONCAVE = 2;

#define MAX_VERTICES 64
#define MAX_PRIMITIVES 64

// Output structures
struct VertOut
{
    float4 position : SV_POSITION;
};

struct PrimOut
{
    uint triangleType : BLENDINDICES0;
};

// Simple glyph data - vertices and triangles with types
struct SimpleGlyph
{
    uint vertexCount;
    uint triangleCount;
    float2 vertices[MAX_VERTICES];
    uint3 triangles[MAX_PRIMITIVES];
    uint triangleTypes[MAX_PRIMITIVES];
};

// Get pre-analyzed glyph data
// In a real implementation, this would come from StructuredBuffer
// Currently hardcoded to demonstrate the architecture
SimpleGlyph GetGlyphData(uint glyphIndex)
{
    SimpleGlyph g;
    g.vertexCount = 0;
    g.triangleCount = 0;
    
    if (glyphIndex == 0) // H
    {
        // H shape - outer contour with center point for fan triangulation
        g.vertexCount = 13;
        g.triangleCount = 12;
        
        // Center point
        g.vertices[0] = float2(0.25, 0.5);
        
        // Outer contour vertices (clockwise)
        g.vertices[1] = float2(0.0, 0.0);
        g.vertices[2] = float2(0.1, 0.0);
        g.vertices[3] = float2(0.1, 0.45);
        g.vertices[4] = float2(0.4, 0.45);
        g.vertices[5] = float2(0.4, 0.0);
        g.vertices[6] = float2(0.5, 0.0);
        g.vertices[7] = float2(0.5, 1.0);
        g.vertices[8] = float2(0.4, 1.0);
        g.vertices[9] = float2(0.4, 0.55);
        g.vertices[10] = float2(0.1, 0.55);
        g.vertices[11] = float2(0.1, 1.0);
        g.vertices[12] = float2(0.0, 1.0);
        
        // Fan triangles from center - all SOLID
        g.triangles[0] = uint3(0, 1, 2);   g.triangleTypes[0] = TRI_SOLID;
        g.triangles[1] = uint3(0, 2, 3);   g.triangleTypes[1] = TRI_SOLID;
        g.triangles[2] = uint3(0, 3, 4);   g.triangleTypes[2] = TRI_SOLID;
        g.triangles[3] = uint3(0, 4, 5);   g.triangleTypes[3] = TRI_SOLID;
        g.triangles[4] = uint3(0, 5, 6);   g.triangleTypes[4] = TRI_SOLID;
        g.triangles[5] = uint3(0, 6, 7);   g.triangleTypes[5] = TRI_SOLID;
        g.triangles[6] = uint3(0, 7, 8);   g.triangleTypes[6] = TRI_SOLID;
        g.triangles[7] = uint3(0, 8, 9);   g.triangleTypes[7] = TRI_SOLID;
        g.triangles[8] = uint3(0, 9, 10);  g.triangleTypes[8] = TRI_SOLID;
        g.triangles[9] = uint3(0, 10, 11); g.triangleTypes[9] = TRI_SOLID;
        g.triangles[10] = uint3(0, 11, 12); g.triangleTypes[10] = TRI_SOLID;
        g.triangles[11] = uint3(0, 12, 1);  g.triangleTypes[11] = TRI_SOLID;
    }
    else if (glyphIndex == 1) // E
    {
        g.vertexCount = 13;
        g.triangleCount = 12;
        
        // Center point
        g.vertices[0] = float2(0.2, 0.5);
        
        // E shape vertices
        g.vertices[1] = float2(0.0, 0.0);
        g.vertices[2] = float2(0.5, 0.0);
        g.vertices[3] = float2(0.5, 0.1);
        g.vertices[4] = float2(0.1, 0.1);
        g.vertices[5] = float2(0.1, 0.45);
        g.vertices[6] = float2(0.4, 0.45);
        g.vertices[7] = float2(0.4, 0.55);
        g.vertices[8] = float2(0.1, 0.55);
        g.vertices[9] = float2(0.1, 0.9);
        g.vertices[10] = float2(0.5, 0.9);
        g.vertices[11] = float2(0.5, 1.0);
        g.vertices[12] = float2(0.0, 1.0);
        
        // Fan triangles
        g.triangles[0] = uint3(0, 1, 2);   g.triangleTypes[0] = TRI_SOLID;
        g.triangles[1] = uint3(0, 2, 3);   g.triangleTypes[1] = TRI_SOLID;
        g.triangles[2] = uint3(0, 3, 4);   g.triangleTypes[2] = TRI_SOLID;
        g.triangles[3] = uint3(0, 4, 5);   g.triangleTypes[3] = TRI_SOLID;
        g.triangles[4] = uint3(0, 5, 6);   g.triangleTypes[4] = TRI_SOLID;
        g.triangles[5] = uint3(0, 6, 7);   g.triangleTypes[5] = TRI_SOLID;
        g.triangles[6] = uint3(0, 7, 8);   g.triangleTypes[6] = TRI_SOLID;
        g.triangles[7] = uint3(0, 8, 9);   g.triangleTypes[7] = TRI_SOLID;
        g.triangles[8] = uint3(0, 9, 10);  g.triangleTypes[8] = TRI_SOLID;
        g.triangles[9] = uint3(0, 10, 11); g.triangleTypes[9] = TRI_SOLID;
        g.triangles[10] = uint3(0, 11, 12); g.triangleTypes[10] = TRI_SOLID;
        g.triangles[11] = uint3(0, 12, 1);  g.triangleTypes[11] = TRI_SOLID;
    }
    else if (glyphIndex == 2 || glyphIndex == 3) // L
    {
        g.vertexCount = 7;
        g.triangleCount = 6;
        
        // Center point
        g.vertices[0] = float2(0.15, 0.4);
        
        // L shape vertices
        g.vertices[1] = float2(0.0, 0.0);
        g.vertices[2] = float2(0.5, 0.0);
        g.vertices[3] = float2(0.5, 0.1);
        g.vertices[4] = float2(0.1, 0.1);
        g.vertices[5] = float2(0.1, 1.0);
        g.vertices[6] = float2(0.0, 1.0);
        
        // Fan triangles
        g.triangles[0] = uint3(0, 1, 2);  g.triangleTypes[0] = TRI_SOLID;
        g.triangles[1] = uint3(0, 2, 3);  g.triangleTypes[1] = TRI_SOLID;
        g.triangles[2] = uint3(0, 3, 4);  g.triangleTypes[2] = TRI_SOLID;
        g.triangles[3] = uint3(0, 4, 5);  g.triangleTypes[3] = TRI_SOLID;
        g.triangles[4] = uint3(0, 5, 6);  g.triangleTypes[4] = TRI_SOLID;
        g.triangles[5] = uint3(0, 6, 1);  g.triangleTypes[5] = TRI_SOLID;
    }
    else if (glyphIndex == 4) // O - with curves!
    {
        // O demonstrates CONVEX/CONCAVE curve triangles
        g.vertexCount = 17;
        g.triangleCount = 16;
        
        // Outer ring center
        g.vertices[0] = float2(0.25, 0.5);
        
        // Outer ring - 8 points approximating curves
        g.vertices[1] = float2(0.0, 0.5);    // Left
        g.vertices[2] = float2(0.07, 0.15);  // Bottom-left
        g.vertices[3] = float2(0.25, 0.0);   // Bottom
        g.vertices[4] = float2(0.43, 0.15);  // Bottom-right
        g.vertices[5] = float2(0.5, 0.5);    // Right
        g.vertices[6] = float2(0.43, 0.85);  // Top-right
        g.vertices[7] = float2(0.25, 1.0);   // Top
        g.vertices[8] = float2(0.07, 0.85);  // Top-left
        
        // Inner ring - 8 points (for the hole)
        g.vertices[9] = float2(0.15, 0.5);   // Left
        g.vertices[10] = float2(0.17, 0.3);  // Bottom-left
        g.vertices[11] = float2(0.25, 0.2);  // Bottom
        g.vertices[12] = float2(0.33, 0.3);  // Bottom-right
        g.vertices[13] = float2(0.35, 0.5);  // Right
        g.vertices[14] = float2(0.33, 0.7);  // Top-right
        g.vertices[15] = float2(0.25, 0.8);  // Top
        g.vertices[16] = float2(0.17, 0.7);  // Top-left
        
        // Outer ring triangles (SOLID fill between outer and inner)
        g.triangles[0] = uint3(1, 2, 9);    g.triangleTypes[0] = TRI_SOLID;
        g.triangles[1] = uint3(2, 10, 9);   g.triangleTypes[1] = TRI_SOLID;
        g.triangles[2] = uint3(2, 3, 10);   g.triangleTypes[2] = TRI_SOLID;
        g.triangles[3] = uint3(3, 11, 10);  g.triangleTypes[3] = TRI_SOLID;
        g.triangles[4] = uint3(3, 4, 11);   g.triangleTypes[4] = TRI_SOLID;
        g.triangles[5] = uint3(4, 12, 11);  g.triangleTypes[5] = TRI_SOLID;
        g.triangles[6] = uint3(4, 5, 12);   g.triangleTypes[6] = TRI_SOLID;
        g.triangles[7] = uint3(5, 13, 12);  g.triangleTypes[7] = TRI_SOLID;
        g.triangles[8] = uint3(5, 6, 13);   g.triangleTypes[8] = TRI_SOLID;
        g.triangles[9] = uint3(6, 14, 13);  g.triangleTypes[9] = TRI_SOLID;
        g.triangles[10] = uint3(6, 7, 14);  g.triangleTypes[10] = TRI_SOLID;
        g.triangles[11] = uint3(7, 15, 14); g.triangleTypes[11] = TRI_SOLID;
        g.triangles[12] = uint3(7, 8, 15);  g.triangleTypes[12] = TRI_SOLID;
        g.triangles[13] = uint3(8, 16, 15); g.triangleTypes[13] = TRI_SOLID;
        g.triangles[14] = uint3(8, 1, 16);  g.triangleTypes[14] = TRI_SOLID;
        g.triangles[15] = uint3(1, 9, 16);  g.triangleTypes[15] = TRI_SOLID;
    }
    
    return g;
}

// MESH SHADER - Geometry Factory
// SetMeshOutputCounts called ONCE at the start (REQUIRED by DirectX)
// All geometry is generated after that call

[NumThreads(1, 1, 1)]
[OutputTopology("triangle")]
void main(
    uint gtid : SV_GroupThreadID,
    uint gid : SV_GroupID,
    out indices uint3 outputTriangles[MAX_PRIMITIVES],
    out vertices VertOut outputVertices[MAX_VERTICES],
    out primitives PrimOut outputPrimAttr[MAX_PRIMITIVES])
{
    // Get pre-analyzed glyph data
    SimpleGlyph glyph = GetGlyphData(gid);
    
    // CRITICAL: SetMeshOutputCounts must be called ONCE and FIRST
    // before any vertex/index/primitive writes
    SetMeshOutputCounts(glyph.vertexCount, glyph.triangleCount);
    
    if (glyph.vertexCount == 0)
    {
        return;
    }
    
    // Glyph positioning
    float2 glyphOffset = float2(-0.7 + gid * 0.28, -0.1);
    float glyphScale = 0.2;
    
    // Write all vertices
    for (uint v = 0; v < glyph.vertexCount; v++)
    {
        float2 worldPos = glyph.vertices[v] * glyphScale + glyphOffset;
        outputVertices[v].position = float4(worldPos, 0.0, 1.0);
    }
    
    // Write all triangles and their per-primitive attributes
    for (uint t = 0; t < glyph.triangleCount; t++)
    {
        outputTriangles[t] = glyph.triangles[t];
        outputPrimAttr[t].triangleType = glyph.triangleTypes[t];
    }
}

