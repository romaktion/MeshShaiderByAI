// Mesh Shader for TTF Font Rendering with Loop-Blinn
// 
// ARCHITECTURE (per GPUOpen article):
// - CPU parses TTF and performs OUTLINE ANALYSIS (convex/concave classification)
// - CPU uploads segment data with per-segment flags (NOT triangles!)
// - MESH SHADER generates final triangles procedurally
// - Pixel shader evaluates curves per-pixel
//
// The CPU NEVER generates renderable triangles.
// All geometry amplification happens HERE in the mesh shader.

// Segment flags (must match C++ SegmentFlags enum)
static const uint SEGMENT_LINEAR = 0;
static const uint SEGMENT_QUADRATIC = 1;
static const uint SEGMENT_CONVEX = 2;
static const uint SEGMENT_CONCAVE = 4;
static const uint SEGMENT_CONTOUR_START = 8;
static const uint SEGMENT_CONTOUR_END = 16;

// Triangle types for Loop-Blinn rendering
static const uint TRI_SOLID = 0;
static const uint TRI_CONVEX = 1;
static const uint TRI_CONCAVE = 2;

#define MAX_VERTICES 128
#define MAX_PRIMITIVES 128

// Input: Outline segment from CPU analysis (NOT geometry!)
struct OutlineSegment
{
    float2 p0;          // Start point
    float2 p1;          // Control point (quadratic) or end (linear)
    float2 p2;          // End point (quadratic only)
    uint flags;         // Segment type + convex/concave
    uint contourId;     // Which contour
};

// Input: Glyph header
struct GlyphHeader
{
    uint segmentStart;
    uint segmentCount;
    uint contourCount;
    uint flags;
    float4 boundingBox; // minX, minY, maxX, maxY
    float advanceWidth;
    float3 padding;
};

// Structured buffers containing CPU analysis data
StructuredBuffer<GlyphHeader> GlyphHeaders : register(t0);
StructuredBuffer<OutlineSegment> Segments : register(t1);

// Constant buffer for rendering parameters
cbuffer RenderParams : register(b0)
{
    float2 screenOffset;
    float scale;
    uint glyphIndex;
};

// Output structures
struct VertOut
{
    float4 position : SV_POSITION;
};

struct PrimOut
{
    uint triangleType : BLENDINDICES0;
};

// CORE GEOMETRY GENERATION
// This is where triangles are created - ON THE GPU!
// The CPU provided segment data with convex/concave flags,
// but the mesh shader decides how to triangulate.

[NumThreads(1, 1, 1)]
[OutputTopology("triangle")]
void main(
    uint gtid : SV_GroupThreadID,
    uint gid : SV_GroupID,
    out indices uint3 outputTriangles[MAX_PRIMITIVES],
    out vertices VertOut outputVertices[MAX_VERTICES],
    out primitives PrimOut outputPrimAttr[MAX_PRIMITIVES])
{
    // Get glyph data from CPU-analyzed buffers
    GlyphHeader header = GlyphHeaders[gid];
    
    if (header.segmentCount == 0)
    {
        SetMeshOutputCounts(0, 0);
        return;
    }
    
    // Calculate glyph position
    float2 glyphOffset = float2(-0.7 + gid * 0.3, 0.0);
    float glyphScale = 0.15;
    
    // MESH SHADER GEOMETRY GENERATION
    // The CPU told us about segments and their convex/concave nature.
    // We now generate the actual triangles.
    
    uint vertexCount = 0;
    uint triangleCount = 0;
    
    // Strategy: For each contour, generate triangles using a simple fan
    // from a center point, then add curve triangles for quadratic segments.
    
    // First pass: calculate center point and add all segment vertices
    float2 center = float2(0, 0);
    uint centerVertexIndex = 0;
    
    // Read all segments and compute center
    uint segmentCount = min(header.segmentCount, MAX_VERTICES / 2 - 1);
    
    for (uint i = 0; i < segmentCount; i++)
    {
        OutlineSegment seg = Segments[header.segmentStart + i];
        center += seg.p0;
    }
    center /= float(segmentCount);
    
    // Add center vertex
    float2 centerWorld = center * glyphScale + glyphOffset;
    outputVertices[vertexCount].position = float4(centerWorld, 0.0, 1.0);
    centerVertexIndex = vertexCount;
    vertexCount++;
    
    // Add segment start points as vertices
    uint firstVertexOfContour = vertexCount;
    uint currentContour = 0xFFFFFFFF;
    
    for (uint i = 0; i < segmentCount; i++)
    {
        OutlineSegment seg = Segments[header.segmentStart + i];
        
        // Track contour changes
        if (seg.contourId != currentContour)
        {
            currentContour = seg.contourId;
            firstVertexOfContour = vertexCount;
        }
        
        // Add vertex for segment start point
        float2 p0World = seg.p0 * glyphScale + glyphOffset;
        outputVertices[vertexCount].position = float4(p0World, 0.0, 1.0);
        vertexCount++;
        
        // For quadratic segments, add control point as vertex
        if (seg.flags & SEGMENT_QUADRATIC)
        {
            float2 p1World = seg.p1 * glyphScale + glyphOffset;
            outputVertices[vertexCount].position = float4(p1World, 0.0, 1.0);
            vertexCount++;
        }
    }
    
    // Set output counts BEFORE writing triangles
    // Calculate: fan triangles + curve triangles
    uint maxTriangles = segmentCount * 2; // Conservative estimate
    triangleCount = 0;
    
    SetMeshOutputCounts(vertexCount, min(maxTriangles, MAX_PRIMITIVES));
    
    // TRIANGLE GENERATION - This is where GPU creates geometry!
    // The convex/concave flags from CPU analysis guide this process.
    
    currentContour = 0xFFFFFFFF;
    uint vertIdx = 1; // Start after center vertex
    
    for (uint i = 0; i < segmentCount && triangleCount < MAX_PRIMITIVES - 2; i++)
    {
        OutlineSegment seg = Segments[header.segmentStart + i];
        
        // Track contour for proper winding
        if (seg.contourId != currentContour)
        {
            currentContour = seg.contourId;
            firstVertexOfContour = vertIdx;
        }
        
        // Get next vertex index (wrap within contour)
        uint nextSegIdx = i + 1;
        bool isLastInContour = (seg.flags & SEGMENT_CONTOUR_END) != 0;
        
        uint nextVertIdx;
        if (isLastInContour)
        {
            nextVertIdx = firstVertexOfContour;
        }
        else if (seg.flags & SEGMENT_QUADRATIC)
        {
            nextVertIdx = vertIdx + 2; // Skip control point
        }
        else
        {
            nextVertIdx = vertIdx + 1;
        }
        
        // Generate fan triangle from center
        // This is a SOLID fill triangle
        if (triangleCount < MAX_PRIMITIVES)
        {
            outputTriangles[triangleCount] = uint3(centerVertexIndex, vertIdx, nextVertIdx);
            outputPrimAttr[triangleCount].triangleType = TRI_SOLID;
            triangleCount++;
        }
        
        // For quadratic segments, add a curve triangle
        // The convex/concave flag determines how it's rendered
        if (seg.flags & SEGMENT_QUADRATIC)
        {
            uint controlVertIdx = vertIdx + 1;
            
            if (triangleCount < MAX_PRIMITIVES)
            {
                // Curve triangle: start, control, end
                outputTriangles[triangleCount] = uint3(vertIdx, controlVertIdx, nextVertIdx);
                
                // Use CPU's convex/concave analysis to set triangle type
                if (seg.flags & SEGMENT_CONVEX)
                {
                    outputPrimAttr[triangleCount].triangleType = TRI_CONVEX;
                }
                else if (seg.flags & SEGMENT_CONCAVE)
                {
                    outputPrimAttr[triangleCount].triangleType = TRI_CONCAVE;
                }
                else
                {
                    outputPrimAttr[triangleCount].triangleType = TRI_SOLID;
                }
                triangleCount++;
            }
            
            vertIdx += 2; // Move past start and control point
        }
        else
        {
            vertIdx++; // Move past start point
        }
    }
    
    // Update final triangle count
    SetMeshOutputCounts(vertexCount, triangleCount);
}

