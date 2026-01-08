// Pixel Shader for Loop-Blinn Font Rendering
//
// ARCHITECTURE (GPUOpen article):
// - Mesh shader generates triangles with per-primitive SOLID/CONVEX/CONCAVE flags
// - Pixel shader receives triangle type and barycentric coordinates
// - For curve triangles, evaluates f(u,v) = u² - v
// - Discards pixels based on triangle type and curve evaluation
//
// This is the same Loop-Blinn technique from the article:
// - SOLID: Always render
// - CONVEX: Discard where f(u,v) > 0 (exterior of bulge)
// - CONCAVE: Discard where f(u,v) < 0 (interior of cut)

static const uint TRI_SOLID = 0;
static const uint TRI_CONVEX = 1;
static const uint TRI_CONCAVE = 2;

struct PixelIn
{
    float4 position : SV_POSITION;
    float3 bary : SV_BARYCENTRICS;  // Barycentric coordinates (automatic)
    uint triangleType : BLENDINDICES0;  // Per-primitive attribute
};

// Compute UV from barycentric coordinates for quadratic Bezier
// Maps triangle vertices to curve parameter space:
// v0 (p0): u=0, v=0
// v1 (ctrl): u=0.5, v=0
// v2 (p2): u=1, v=1
float2 ComputeUV(float3 bary)
{
    float u = bary.x * 0.0 + bary.y * 0.5 + bary.z * 1.0;
    float v = bary.x * 0.0 + bary.y * 0.0 + bary.z * 1.0;
    return float2(u, v);
}

// Evaluate implicit quadratic Bezier curve equation
// f(u,v) = u² - v
// Points on curve: f = 0
// Interior (filled for CONVEX): f < 0
// Exterior: f > 0
float EvaluateCurve(float2 uv)
{
    return uv.x * uv.x - uv.y;
}

float4 main(PixelIn input) : SV_TARGET
{
    uint triType = input.triangleType;
    
    // For curve triangles, evaluate the implicit curve
    if (triType == TRI_CONVEX || triType == TRI_CONCAVE)
    {
        float2 uv = ComputeUV(input.bary);
        float curveVal = EvaluateCurve(uv);
        
        // CONVEX curves: bulge outward
        // Keep pixels where curveVal <= 0 (on or inside curve)
        // Discard pixels where curveVal > 0 (outside curve)
        if (triType == TRI_CONVEX && curveVal > 0.0)
        {
            discard;
        }
        
        // CONCAVE curves: cut inward (creates holes)
        // Keep pixels where curveVal >= 0 (on or outside curve)
        // Discard pixels where curveVal < 0 (inside curve = hole)
        if (triType == TRI_CONCAVE && curveVal < 0.0)
        {
            discard;
        }
    }
    
    // SOLID triangles and passing curve pixels render white
    return float4(1.0, 1.0, 1.0, 1.0);
}

