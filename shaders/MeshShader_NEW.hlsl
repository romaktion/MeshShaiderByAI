// Mesh Shader for Vector Font Rendering
// Following GPUOpen article approach:
// Vector segments → Mesh Shader Amplification → Stroke Geometry
//
// Architecture:
// 1. Glyphs defined as vector segments (line segments)
// 2. Each mesh shader invocation processes segments and expands them into quads
// 3. Geometry amplification happens entirely on GPU

#define MAX_VERTICES 64
#define MAX_PRIMITIVES 32
#define MAX_SEGMENTS_PER_GLYPH 16

struct Vertex
{
    float4 position : SV_Position;
    float4 color : COLOR;
};

// Vector segment representation (the DATA, not geometry)
struct Segment
{
    float2 p0;  // Start point in glyph-local space
    float2 p1;  // End point in glyph-local space
};

// Glyph definition as vector path
struct GlyphPath
{
    uint segmentCount;
    Segment segments[MAX_SEGMENTS_PER_GLYPH];
};

// Hardcoded glyph definitions (vector outlines, not geometry)
GlyphPath GetGlyphPath(uint glyphIndex)
{
    GlyphPath path;
    
    if (glyphIndex == 0) // H
    {
        path.segmentCount = 3;
        // Left vertical stroke
        path.segments[0].p0 = float2(0.0, 0.0);
        path.segments[0].p1 = float2(0.0, 1.0);
        // Right vertical stroke
        path.segments[1].p0 = float2(0.5, 0.0);
        path.segments[1].p1 = float2(0.5, 1.0);
        // Horizontal middle stroke
        path.segments[2].p0 = float2(0.0, 0.5);
        path.segments[2].p1 = float2(0.5, 0.5);
    }
    else if (glyphIndex == 1) // E
    {
        path.segmentCount = 4;
        // Vertical stroke
        path.segments[0].p0 = float2(0.0, 0.0);
        path.segments[0].p1 = float2(0.0, 1.0);
        // Top horizontal
        path.segments[1].p0 = float2(0.0, 1.0);
        path.segments[1].p1 = float2(0.5, 1.0);
        // Middle horizontal (shorter)
        path.segments[2].p0 = float2(0.0, 0.5);
        path.segments[2].p1 = float2(0.35, 0.5);
        // Bottom horizontal
        path.segments[3].p0 = float2(0.0, 0.0);
        path.segments[3].p1 = float2(0.5, 0.0);
    }
    else if (glyphIndex == 2 || glyphIndex == 3) // L
    {
        path.segmentCount = 2;
        // Vertical stroke
        path.segments[0].p0 = float2(0.0, 0.0);
        path.segments[0].p1 = float2(0.0, 1.0);
        // Bottom horizontal
        path.segments[1].p0 = float2(0.0, 0.0);
        path.segments[1].p1 = float2(0.5, 0.0);
    }
    else if (glyphIndex == 4) // O
    {
        path.segmentCount = 4;
        // Left vertical
        path.segments[0].p0 = float2(0.0, 0.0);
        path.segments[0].p1 = float2(0.0, 1.0);
        // Top horizontal
        path.segments[1].p0 = float2(0.0, 1.0);
        path.segments[1].p1 = float2(0.5, 1.0);
        // Right vertical
        path.segments[2].p0 = float2(0.5, 1.0);
        path.segments[2].p1 = float2(0.5, 0.0);
        // Bottom horizontal
        path.segments[3].p0 = float2(0.5, 0.0);
        path.segments[3].p1 = float2(0.0, 0.0);
    }
    else
    {
        path.segmentCount = 0;
    }
    
    return path;
}

// CORE AMPLIFICATION FUNCTION
// Expands a line segment into a stroked quad (2 triangles)
// This is the GPU geometry generation as described in the article
void ExpandSegmentToQuad(
    Segment seg,
    float strokeWidth,
    float2 offset,
    float scale,
    inout Vertex verts[MAX_VERTICES],
    inout uint3 tris[MAX_PRIMITIVES],
    inout uint vidx,
    inout uint tidx)
{
    // Transform segment to world space
    float2 p0 = seg.p0 * scale + offset;
    float2 p1 = seg.p1 * scale + offset;
    
    // Calculate perpendicular for stroke width
    float2 dir = p1 - p0;
    float len = length(dir);
    
    if (len < 0.001) return; // Degenerate segment
    
    dir = dir / len;
    float2 perp = float2(-dir.y, dir.x) * strokeWidth * 0.5;
    
    // Generate quad vertices (4 corners of the stroke)
    uint baseVert = vidx;
    
    // Corner 1: p0 + perp
    verts[vidx].position = float4(p0 + perp, 0.0, 1.0);
    verts[vidx].color = float4(1.0, 1.0, 1.0, 1.0);
    vidx++;
    
    // Corner 2: p1 + perp
    verts[vidx].position = float4(p1 + perp, 0.0, 1.0);
    verts[vidx].color = float4(1.0, 1.0, 1.0, 1.0);
    vidx++;
    
    // Corner 3: p1 - perp
    verts[vidx].position = float4(p1 - perp, 0.0, 1.0);
    verts[vidx].color = float4(1.0, 1.0, 1.0, 1.0);
    vidx++;
    
    // Corner 4: p0 - perp
    verts[vidx].position = float4(p0 - perp, 0.0, 1.0);
    verts[vidx].color = float4(1.0, 1.0, 1.0, 1.0);
    vidx++;
    
    // Generate two triangles for the quad
    tris[tidx] = uint3(baseVert + 0, baseVert + 1, baseVert + 2);
    tidx++;
    
    tris[tidx] = uint3(baseVert + 0, baseVert + 2, baseVert + 3);
    tidx++;
}

// Mesh Shader Entry Point
// One invocation per glyph
[outputtopology("triangle")]
[numthreads(1, 1, 1)]
void main(
    uint gtid : SV_GroupThreadID,
    uint gid : SV_GroupID,
    out vertices Vertex verts[MAX_VERTICES],
    out indices uint3 tris[MAX_PRIMITIVES])
{
    // Each thread group processes one glyph of "HELLO"
    const uint glyphIndex = gid;
    
    // Get the vector path for this glyph
    GlyphPath path = GetGlyphPath(glyphIndex);
    
    // Positioning parameters
    const float letterSpacing = 0.3;
    const float startX = -0.7;
    const float glyphScale = 0.16;  // Scale from glyph-local [0,1] space
    const float strokeWidth = 0.016; // Adjustable stroke thickness
    
    // Calculate glyph position in screen space
    float2 glyphOffset = float2(startX + glyphIndex * letterSpacing, -0.08);
    
    // Calculate output counts
    // Each segment expands to 4 vertices and 2 triangles
    uint vertexCount = path.segmentCount * 4;
    uint triangleCount = path.segmentCount * 2;
    
    // CRITICAL: Set output counts BEFORE any writes
    SetMeshOutputCounts(vertexCount, triangleCount);
    
    // GEOMETRY AMPLIFICATION STAGE
    // Process each vector segment and expand it to geometry
    uint vidx = 0;
    uint tidx = 0;
    
    for (uint i = 0; i < path.segmentCount; i++)
    {
        // This is the key operation from the article:
        // Vector segment → GPU expansion → Stroke geometry
        ExpandSegmentToQuad(
            path.segments[i],
            strokeWidth,
            glyphOffset,
            glyphScale,
            verts,
            tris,
            vidx,
            tidx);
    }
}

