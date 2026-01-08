// Mesh Shader for Font Rendering
// Generates readable letter shapes for "HELLO"

#define MAX_VERTICES 64
#define MAX_PRIMITIVES 32

struct Vertex
{
    float4 position : SV_Position;
    float4 color : COLOR;
};

// Mesh Shader Entry Point
[outputtopology("triangle")]
[numthreads(1, 1, 1)]
void main(
    uint gtid : SV_GroupThreadID,
    uint gid : SV_GroupID,
    out vertices Vertex verts[MAX_VERTICES],
    out indices uint3 tris[MAX_PRIMITIVES])
{
    // Each thread group generates one letter of "HELLO"
    const uint letterIndex = gid;
    
    // Screen space positioning
    const float letterSpacing = 0.3;
    const float startX = -0.7;
    const float letterX = startX + letterIndex * letterSpacing;
    const float letterY = 0.0;
    const float scale = 0.2;
    
    // Stroke dimensions
    const float strokeWidth = 0.08 * scale;
    const float letterHeight = 0.8 * scale;
    const float letterWidth = 0.5 * scale;
    
    // Calculate vertex and triangle counts based on letter
    uint vcount = 0;
    uint tcount = 0;
    
    if (letterIndex == 0) // H - 3 rectangles
    {
        vcount = 12;
        tcount = 6;
    }
    else if (letterIndex == 1) // E - 4 rectangles
    {
        vcount = 16;
        tcount = 8;
    }
    else if (letterIndex == 2 || letterIndex == 3) // L - 2 rectangles
    {
        vcount = 8;
        tcount = 4;
    }
    else if (letterIndex == 4) // O - 4 rectangles
    {
        vcount = 16;
        tcount = 8;
    }
    
    // CRITICAL: SetMeshOutputCounts MUST be called before any vertex/index writes
    SetMeshOutputCounts(vcount, tcount);
    
    // Now generate geometry based on letter
    uint vidx = 0;
    uint tidx = 0;
    
    if (letterIndex == 0) // H
    {
        // Left vertical bar
        float x = letterX;
        float y = letterY - letterHeight * 0.5;
        float w = strokeWidth;
        float h = letterHeight;
        
        verts[vidx].position = float4(x, y + h, 0.0, 1.0);
        verts[vidx].color = float4(1.0, 1.0, 1.0, 1.0);
        verts[vidx+1].position = float4(x + w, y + h, 0.0, 1.0);
        verts[vidx+1].color = float4(1.0, 1.0, 1.0, 1.0);
        verts[vidx+2].position = float4(x + w, y, 0.0, 1.0);
        verts[vidx+2].color = float4(1.0, 1.0, 1.0, 1.0);
        verts[vidx+3].position = float4(x, y, 0.0, 1.0);
        verts[vidx+3].color = float4(1.0, 1.0, 1.0, 1.0);
        
        tris[tidx] = uint3(vidx, vidx+1, vidx+2);
        tris[tidx+1] = uint3(vidx, vidx+2, vidx+3);
        vidx += 4;
        tidx += 2;
        
        // Right vertical bar
        x = letterX + letterWidth - strokeWidth;
        verts[vidx].position = float4(x, y + h, 0.0, 1.0);
        verts[vidx].color = float4(1.0, 1.0, 1.0, 1.0);
        verts[vidx+1].position = float4(x + w, y + h, 0.0, 1.0);
        verts[vidx+1].color = float4(1.0, 1.0, 1.0, 1.0);
        verts[vidx+2].position = float4(x + w, y, 0.0, 1.0);
        verts[vidx+2].color = float4(1.0, 1.0, 1.0, 1.0);
        verts[vidx+3].position = float4(x, y, 0.0, 1.0);
        verts[vidx+3].color = float4(1.0, 1.0, 1.0, 1.0);
        
        tris[tidx] = uint3(vidx, vidx+1, vidx+2);
        tris[tidx+1] = uint3(vidx, vidx+2, vidx+3);
        vidx += 4;
        tidx += 2;
        
        // Horizontal middle bar
        x = letterX + strokeWidth;
        y = letterY - strokeWidth * 0.5;
        w = letterWidth - strokeWidth * 2.0;
        h = strokeWidth;
        
        verts[vidx].position = float4(x, y + h, 0.0, 1.0);
        verts[vidx].color = float4(1.0, 1.0, 1.0, 1.0);
        verts[vidx+1].position = float4(x + w, y + h, 0.0, 1.0);
        verts[vidx+1].color = float4(1.0, 1.0, 1.0, 1.0);
        verts[vidx+2].position = float4(x + w, y, 0.0, 1.0);
        verts[vidx+2].color = float4(1.0, 1.0, 1.0, 1.0);
        verts[vidx+3].position = float4(x, y, 0.0, 1.0);
        verts[vidx+3].color = float4(1.0, 1.0, 1.0, 1.0);
        
        tris[tidx] = uint3(vidx, vidx+1, vidx+2);
        tris[tidx+1] = uint3(vidx, vidx+2, vidx+3);
    }
    else if (letterIndex == 1) // E
    {
        float x = letterX;
        float y = letterY - letterHeight * 0.5;
        float w = strokeWidth;
        float h = letterHeight;
        
        // Vertical bar
        verts[vidx].position = float4(x, y + h, 0.0, 1.0);
        verts[vidx].color = float4(1.0, 1.0, 1.0, 1.0);
        verts[vidx+1].position = float4(x + w, y + h, 0.0, 1.0);
        verts[vidx+1].color = float4(1.0, 1.0, 1.0, 1.0);
        verts[vidx+2].position = float4(x + w, y, 0.0, 1.0);
        verts[vidx+2].color = float4(1.0, 1.0, 1.0, 1.0);
        verts[vidx+3].position = float4(x, y, 0.0, 1.0);
        verts[vidx+3].color = float4(1.0, 1.0, 1.0, 1.0);
        
        tris[tidx] = uint3(vidx, vidx+1, vidx+2);
        tris[tidx+1] = uint3(vidx, vidx+2, vidx+3);
        vidx += 4;
        tidx += 2;
        
        // Top horizontal bar
        x = letterX + strokeWidth;
        y = letterY + letterHeight * 0.5 - strokeWidth;
        w = letterWidth - strokeWidth;
        h = strokeWidth;
        
        verts[vidx].position = float4(x, y + h, 0.0, 1.0);
        verts[vidx].color = float4(1.0, 1.0, 1.0, 1.0);
        verts[vidx+1].position = float4(x + w, y + h, 0.0, 1.0);
        verts[vidx+1].color = float4(1.0, 1.0, 1.0, 1.0);
        verts[vidx+2].position = float4(x + w, y, 0.0, 1.0);
        verts[vidx+2].color = float4(1.0, 1.0, 1.0, 1.0);
        verts[vidx+3].position = float4(x, y, 0.0, 1.0);
        verts[vidx+3].color = float4(1.0, 1.0, 1.0, 1.0);
        
        tris[tidx] = uint3(vidx, vidx+1, vidx+2);
        tris[tidx+1] = uint3(vidx, vidx+2, vidx+3);
        vidx += 4;
        tidx += 2;
        
        // Middle horizontal bar
        w = letterWidth * 0.7 - strokeWidth;
        y = letterY - strokeWidth * 0.5;
        
        verts[vidx].position = float4(x, y + h, 0.0, 1.0);
        verts[vidx].color = float4(1.0, 1.0, 1.0, 1.0);
        verts[vidx+1].position = float4(x + w, y + h, 0.0, 1.0);
        verts[vidx+1].color = float4(1.0, 1.0, 1.0, 1.0);
        verts[vidx+2].position = float4(x + w, y, 0.0, 1.0);
        verts[vidx+2].color = float4(1.0, 1.0, 1.0, 1.0);
        verts[vidx+3].position = float4(x, y, 0.0, 1.0);
        verts[vidx+3].color = float4(1.0, 1.0, 1.0, 1.0);
        
        tris[tidx] = uint3(vidx, vidx+1, vidx+2);
        tris[tidx+1] = uint3(vidx, vidx+2, vidx+3);
        vidx += 4;
        tidx += 2;
        
        // Bottom horizontal bar
        w = letterWidth - strokeWidth;
        y = letterY - letterHeight * 0.5;
        
        verts[vidx].position = float4(x, y + h, 0.0, 1.0);
        verts[vidx].color = float4(1.0, 1.0, 1.0, 1.0);
        verts[vidx+1].position = float4(x + w, y + h, 0.0, 1.0);
        verts[vidx+1].color = float4(1.0, 1.0, 1.0, 1.0);
        verts[vidx+2].position = float4(x + w, y, 0.0, 1.0);
        verts[vidx+2].color = float4(1.0, 1.0, 1.0, 1.0);
        verts[vidx+3].position = float4(x, y, 0.0, 1.0);
        verts[vidx+3].color = float4(1.0, 1.0, 1.0, 1.0);
        
        tris[tidx] = uint3(vidx, vidx+1, vidx+2);
        tris[tidx+1] = uint3(vidx, vidx+2, vidx+3);
    }
    else if (letterIndex == 2 || letterIndex == 3) // L
    {
        float x = letterX;
        float y = letterY - letterHeight * 0.5;
        float w = strokeWidth;
        float h = letterHeight;
        
        // Vertical bar
        verts[vidx].position = float4(x, y + h, 0.0, 1.0);
        verts[vidx].color = float4(1.0, 1.0, 1.0, 1.0);
        verts[vidx+1].position = float4(x + w, y + h, 0.0, 1.0);
        verts[vidx+1].color = float4(1.0, 1.0, 1.0, 1.0);
        verts[vidx+2].position = float4(x + w, y, 0.0, 1.0);
        verts[vidx+2].color = float4(1.0, 1.0, 1.0, 1.0);
        verts[vidx+3].position = float4(x, y, 0.0, 1.0);
        verts[vidx+3].color = float4(1.0, 1.0, 1.0, 1.0);
        
        tris[tidx] = uint3(vidx, vidx+1, vidx+2);
        tris[tidx+1] = uint3(vidx, vidx+2, vidx+3);
        vidx += 4;
        tidx += 2;
        
        // Bottom horizontal bar
        x = letterX + strokeWidth;
        w = letterWidth - strokeWidth;
        h = strokeWidth;
        
        verts[vidx].position = float4(x, y + h, 0.0, 1.0);
        verts[vidx].color = float4(1.0, 1.0, 1.0, 1.0);
        verts[vidx+1].position = float4(x + w, y + h, 0.0, 1.0);
        verts[vidx+1].color = float4(1.0, 1.0, 1.0, 1.0);
        verts[vidx+2].position = float4(x + w, y, 0.0, 1.0);
        verts[vidx+2].color = float4(1.0, 1.0, 1.0, 1.0);
        verts[vidx+3].position = float4(x, y, 0.0, 1.0);
        verts[vidx+3].color = float4(1.0, 1.0, 1.0, 1.0);
        
        tris[tidx] = uint3(vidx, vidx+1, vidx+2);
        tris[tidx+1] = uint3(vidx, vidx+2, vidx+3);
    }
    else if (letterIndex == 4) // O
    {
        float x = letterX;
        float y = letterY - letterHeight * 0.5 + strokeWidth;
        float w = strokeWidth;
        float h = letterHeight - strokeWidth * 2.0;
        
        // Left vertical bar
        verts[vidx].position = float4(x, y + h, 0.0, 1.0);
        verts[vidx].color = float4(1.0, 1.0, 1.0, 1.0);
        verts[vidx+1].position = float4(x + w, y + h, 0.0, 1.0);
        verts[vidx+1].color = float4(1.0, 1.0, 1.0, 1.0);
        verts[vidx+2].position = float4(x + w, y, 0.0, 1.0);
        verts[vidx+2].color = float4(1.0, 1.0, 1.0, 1.0);
        verts[vidx+3].position = float4(x, y, 0.0, 1.0);
        verts[vidx+3].color = float4(1.0, 1.0, 1.0, 1.0);
        
        tris[tidx] = uint3(vidx, vidx+1, vidx+2);
        tris[tidx+1] = uint3(vidx, vidx+2, vidx+3);
        vidx += 4;
        tidx += 2;
        
        // Right vertical bar
        x = letterX + letterWidth - strokeWidth;
        
        verts[vidx].position = float4(x, y + h, 0.0, 1.0);
        verts[vidx].color = float4(1.0, 1.0, 1.0, 1.0);
        verts[vidx+1].position = float4(x + w, y + h, 0.0, 1.0);
        verts[vidx+1].color = float4(1.0, 1.0, 1.0, 1.0);
        verts[vidx+2].position = float4(x + w, y, 0.0, 1.0);
        verts[vidx+2].color = float4(1.0, 1.0, 1.0, 1.0);
        verts[vidx+3].position = float4(x, y, 0.0, 1.0);
        verts[vidx+3].color = float4(1.0, 1.0, 1.0, 1.0);
        
        tris[tidx] = uint3(vidx, vidx+1, vidx+2);
        tris[tidx+1] = uint3(vidx, vidx+2, vidx+3);
        vidx += 4;
        tidx += 2;
        
        // Top horizontal bar
        x = letterX;
        y = letterY + letterHeight * 0.5 - strokeWidth;
        w = letterWidth;
        h = strokeWidth;
        
        verts[vidx].position = float4(x, y + h, 0.0, 1.0);
        verts[vidx].color = float4(1.0, 1.0, 1.0, 1.0);
        verts[vidx+1].position = float4(x + w, y + h, 0.0, 1.0);
        verts[vidx+1].color = float4(1.0, 1.0, 1.0, 1.0);
        verts[vidx+2].position = float4(x + w, y, 0.0, 1.0);
        verts[vidx+2].color = float4(1.0, 1.0, 1.0, 1.0);
        verts[vidx+3].position = float4(x, y, 0.0, 1.0);
        verts[vidx+3].color = float4(1.0, 1.0, 1.0, 1.0);
        
        tris[tidx] = uint3(vidx, vidx+1, vidx+2);
        tris[tidx+1] = uint3(vidx, vidx+2, vidx+3);
        vidx += 4;
        tidx += 2;
        
        // Bottom horizontal bar
        y = letterY - letterHeight * 0.5;
        
        verts[vidx].position = float4(x, y + h, 0.0, 1.0);
        verts[vidx].color = float4(1.0, 1.0, 1.0, 1.0);
        verts[vidx+1].position = float4(x + w, y + h, 0.0, 1.0);
        verts[vidx+1].color = float4(1.0, 1.0, 1.0, 1.0);
        verts[vidx+2].position = float4(x + w, y, 0.0, 1.0);
        verts[vidx+2].color = float4(1.0, 1.0, 1.0, 1.0);
        verts[vidx+3].position = float4(x, y, 0.0, 1.0);
        verts[vidx+3].color = float4(1.0, 1.0, 1.0, 1.0);
        
        tris[tidx] = uint3(vidx, vidx+1, vidx+2);
        tris[tidx+1] = uint3(vidx, vidx+2, vidx+3);
    }
}

