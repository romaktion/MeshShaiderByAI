// Mesh Shader Font Rendering - Loop-Blinn Method
// Based on GPUOpen article: "Mesh shaders: font and vector art rendering with mesh shaders"
// https://gpuopen.com/learn/mesh_shaders/mesh_shaders-font_and_vector_art_rendering_with_mesh_shaders/
//
// Technique:
// - Glyphs represented as quadratic Bézier curves (from TTF)
// - Per-primitive attributes mark triangle type (SOLID, CONVEX, CONCAVE)
// - Pixel shader evaluates curve equation and discards as needed
// - Achieves infinite level-of-detail

// Triangle types for Loop-Blinn rendering
static const uint SOLID = 0;
static const uint CONVEX = 1;
static const uint CONCAVE = 2;

// Maximum vertices and primitives per glyph
#define MAX_VERTICES 64
#define MAX_PRIMITIVES 128

// Vertex output from mesh shader
struct VertOut
{
    float4 position : SV_POSITION;
};

// Per-primitive output (new with mesh shaders!)
struct PrimOut
{
    uint triangleType : BLENDINDICES0;
};

// Pixel shader input (includes per-primitive data)
struct PixelIn
{
    float4 position : SV_POSITION;
    float3 bary : SV_BARYCENTRICS;  // Barycentric coordinates
    uint triangleType : BLENDINDICES0;
};

// Glyph definition structure
struct Glyph
{
    uint vertexCount;
    uint triangleCount;
    float2 vertices[MAX_VERTICES];
    uint3 indices[MAX_PRIMITIVES];
    uint primitiveTypes[MAX_PRIMITIVES];
};

// Hardcoded glyph definitions (simplified for demonstration)
// In production, these would come from TTF font parsing
Glyph GetGlyph(uint glyphIndex)
{
    Glyph g;
    
    if (glyphIndex == 0) // H
    {
        // Simplified H using filled rectangles
        g.vertexCount = 12;
        g.triangleCount = 6;
        
        // Left vertical bar
        g.vertices[0] = float2(0.0, 0.0);
        g.vertices[1] = float2(0.1, 0.0);
        g.vertices[2] = float2(0.1, 1.0);
        g.vertices[3] = float2(0.0, 1.0);
        
        // Right vertical bar
        g.vertices[4] = float2(0.4, 0.0);
        g.vertices[5] = float2(0.5, 0.0);
        g.vertices[6] = float2(0.5, 1.0);
        g.vertices[7] = float2(0.4, 1.0);
        
        // Middle horizontal bar
        g.vertices[8] = float2(0.1, 0.45);
        g.vertices[9] = float2(0.4, 0.45);
        g.vertices[10] = float2(0.4, 0.55);
        g.vertices[11] = float2(0.1, 0.55);
        
        // All SOLID triangles for H
        g.indices[0] = uint3(0, 1, 2);
        g.indices[1] = uint3(0, 2, 3);
        g.indices[2] = uint3(4, 5, 6);
        g.indices[3] = uint3(4, 6, 7);
        g.indices[4] = uint3(8, 9, 10);
        g.indices[5] = uint3(8, 10, 11);
        
        for (uint i = 0; i < 6; i++)
            g.primitiveTypes[i] = SOLID;
    }
    else if (glyphIndex == 1) // E
    {
        g.vertexCount = 16;
        g.triangleCount = 8;
        
        // Vertical bar
        g.vertices[0] = float2(0.0, 0.0);
        g.vertices[1] = float2(0.1, 0.0);
        g.vertices[2] = float2(0.1, 1.0);
        g.vertices[3] = float2(0.0, 1.0);
        
        // Top bar
        g.vertices[4] = float2(0.1, 0.9);
        g.vertices[5] = float2(0.5, 0.9);
        g.vertices[6] = float2(0.5, 1.0);
        g.vertices[7] = float2(0.1, 1.0);
        
        // Middle bar
        g.vertices[8] = float2(0.1, 0.45);
        g.vertices[9] = float2(0.4, 0.45);
        g.vertices[10] = float2(0.4, 0.55);
        g.vertices[11] = float2(0.1, 0.55);
        
        // Bottom bar
        g.vertices[12] = float2(0.1, 0.0);
        g.vertices[13] = float2(0.5, 0.0);
        g.vertices[14] = float2(0.5, 0.1);
        g.vertices[15] = float2(0.1, 0.1);
        
        g.indices[0] = uint3(0, 1, 2);
        g.indices[1] = uint3(0, 2, 3);
        g.indices[2] = uint3(4, 5, 6);
        g.indices[3] = uint3(4, 6, 7);
        g.indices[4] = uint3(8, 9, 10);
        g.indices[5] = uint3(8, 10, 11);
        g.indices[6] = uint3(12, 13, 14);
        g.indices[7] = uint3(12, 14, 15);
        
        for (uint i = 0; i < 8; i++)
            g.primitiveTypes[i] = SOLID;
    }
    else if (glyphIndex == 2 || glyphIndex == 3) // L
    {
        g.vertexCount = 8;
        g.triangleCount = 4;
        
        // Vertical bar
        g.vertices[0] = float2(0.0, 0.0);
        g.vertices[1] = float2(0.1, 0.0);
        g.vertices[2] = float2(0.1, 1.0);
        g.vertices[3] = float2(0.0, 1.0);
        
        // Bottom bar
        g.vertices[4] = float2(0.1, 0.0);
        g.vertices[5] = float2(0.5, 0.0);
        g.vertices[6] = float2(0.5, 0.1);
        g.vertices[7] = float2(0.1, 0.1);
        
        g.indices[0] = uint3(0, 1, 2);
        g.indices[1] = uint3(0, 2, 3);
        g.indices[2] = uint3(4, 5, 6);
        g.indices[3] = uint3(4, 6, 7);
        
        for (uint i = 0; i < 4; i++)
            g.primitiveTypes[i] = SOLID;
    }
    else if (glyphIndex == 4) // O - with curved rendering!
    {
        // This demonstrates the Loop-Blinn technique with CONVEX/CONCAVE curves
        g.vertexCount = 16;
        g.triangleCount = 12;
        
        // Outer ring vertices (for CONVEX curves)
        g.vertices[0] = float2(0.25, 0.0);   // Bottom
        g.vertices[1] = float2(0.5, 0.25);   // Right-bottom control
        g.vertices[2] = float2(0.5, 0.5);    // Right
        g.vertices[3] = float2(0.5, 0.75);   // Right-top control
        g.vertices[4] = float2(0.25, 1.0);   // Top
        g.vertices[5] = float2(0.0, 0.75);   // Left-top control
        g.vertices[6] = float2(0.0, 0.5);    // Left
        g.vertices[7] = float2(0.0, 0.25);   // Left-bottom control
        
        // Inner ring vertices (for CONCAVE curves)
        g.vertices[8] = float2(0.25, 0.15);  // Bottom
        g.vertices[9] = float2(0.35, 0.25);  // Right-bottom control
        g.vertices[10] = float2(0.35, 0.5);  // Right
        g.vertices[11] = float2(0.35, 0.75); // Right-top control
        g.vertices[12] = float2(0.25, 0.85); // Top
        g.vertices[13] = float2(0.15, 0.75); // Left-top control
        g.vertices[14] = float2(0.15, 0.5);  // Left
        g.vertices[15] = float2(0.15, 0.25); // Left-bottom control
        
        // CONVEX curve triangles (outer curves)
        g.indices[0] = uint3(0, 1, 2);
        g.primitiveTypes[0] = CONVEX;
        g.indices[1] = uint3(2, 3, 4);
        g.primitiveTypes[1] = CONVEX;
        g.indices[2] = uint3(4, 5, 6);
        g.primitiveTypes[2] = CONVEX;
        g.indices[3] = uint3(6, 7, 0);
        g.primitiveTypes[3] = CONVEX;
        
        // CONCAVE curve triangles (inner curves - subtracted)
        g.indices[4] = uint3(8, 9, 10);
        g.primitiveTypes[4] = CONCAVE;
        g.indices[5] = uint3(10, 11, 12);
        g.primitiveTypes[5] = CONCAVE;
        g.indices[6] = uint3(12, 13, 14);
        g.primitiveTypes[6] = CONCAVE;
        g.indices[7] = uint3(14, 15, 8);
        g.primitiveTypes[7] = CONCAVE;
        
        // SOLID fill triangles (connecting outer and inner)
        g.indices[8] = uint3(0, 2, 8);
        g.primitiveTypes[8] = SOLID;
        g.indices[9] = uint3(2, 10, 8);
        g.primitiveTypes[9] = SOLID;
        g.indices[10] = uint3(2, 4, 10);
        g.primitiveTypes[10] = SOLID;
        g.indices[11] = uint3(4, 12, 10);
        g.primitiveTypes[11] = SOLID;
        
        g.triangleCount = 12;
    }
    else
    {
        g.vertexCount = 0;
        g.triangleCount = 0;
    }
    
    return g;
}

// Mesh Shader Entry Point
// Uses per-primitive attributes as described in the article
[NumThreads(128, 1, 1)]
[OutputTopology("triangle")]
void main(
    uint gtid : SV_GroupThreadID,
    uint gid : SV_GroupID,
    out indices uint3 outputTriangles[MAX_PRIMITIVES],
    out vertices VertOut outputVertices[MAX_VERTICES],
    out primitives PrimOut outputPrimAttr[MAX_PRIMITIVES])
{
    // Get glyph for this thread group
    Glyph glyph = GetGlyph(gid);
    
    // Position parameters
    const float letterSpacing = 0.3;
    const float startX = -0.7;
    const float scale = 0.16;
    float2 offset = float2(startX + gid * letterSpacing, -0.08);
    
    // Set output counts
    SetMeshOutputCounts(glyph.vertexCount, glyph.triangleCount);
    
    // Write triangle indices and per-primitive attributes
    if (gtid < glyph.triangleCount)
    {
        outputTriangles[gtid] = glyph.indices[gtid];
        
        // This is the key feature from the article:
        // Per-primitive attributes stored with each triangle
        outputPrimAttr[gtid].triangleType = glyph.primitiveTypes[gtid];
    }
    
    // Write vertices
    if (gtid < glyph.vertexCount)
    {
        float2 pos = glyph.vertices[gtid] * scale + offset;
        outputVertices[gtid].position = float4(pos, 0.0, 1.0);
    }
}

