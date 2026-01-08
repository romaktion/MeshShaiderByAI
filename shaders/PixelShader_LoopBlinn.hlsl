// Pixel Shader for Loop-Blinn Font Rendering
// Based on GPUOpen article
//
// Key technique:
// - Uses barycentric coordinates to compute UV for quadratic Bézier evaluation
// - Evaluates curve equation: f(u,v) = u² - v
// - Discards pixels based on triangle type and curve evaluation
// - CONVEX: discard if f(u,v) > 0 (outside curve)
// - CONCAVE: discard if f(u,v) < 0 (inside curve)
// - SOLID: always render

// Triangle types (must match mesh shader)
static const uint SOLID = 0;
static const uint CONVEX = 1;
static const uint CONCAVE = 2;

struct PixelIn
{
    float4 position : SV_POSITION;
    float3 bary : SV_BARYCENTRICS;  // Barycentric coordinates (automatic with mesh shaders)
    uint triangleType : BLENDINDICES0;  // Per-primitive attribute
};

// Compute UV coordinates from barycentric coordinates
// This maps the triangle to the curve's parameter space
float2 computeUV(const float3 bary)
{
    // For quadratic Bézier curves, the mapping is:
    // Vertex 0 (start): u=0, v=0
    // Vertex 1 (control): u=0.5, v=0
    // Vertex 2 (end): u=1, v=1
    const float u = bary.x * 0.0 + bary.y * 0.5 + bary.z * 1.0;
    const float v = bary.x * 0.0 + bary.y * 0.0 + bary.z * 1.0;
    return float2(u, v);
}

// Evaluate quadratic Bézier curve equation
// The implicit curve equation is: f(u,v) = u² - v
// Points on the curve satisfy f(u,v) = 0
// Points inside (filled) satisfy f(u,v) < 0 for CONVEX, > 0 for CONCAVE
float computeQuadraticBezierFunction(const float2 uv)
{
    return uv.x * uv.x - uv.y;
}

float4 main(PixelIn input) : SV_TARGET
{
    const uint triangleType = input.triangleType;
    
    // For curved triangles, evaluate the Bézier equation
    if (triangleType == CONVEX || triangleType == CONCAVE)
    {
        float2 uv = computeUV(input.bary);
        float curveValue = computeQuadraticBezierFunction(uv);
        
        // Discard pixels outside the curve
        // CONVEX: keep interior (curveValue <= 0), discard exterior (curveValue > 0)
        // CONCAVE: opposite - this creates holes
        if ((triangleType == CONVEX && curveValue > 0.0) ||
            (triangleType == CONCAVE && curveValue < 0.0))
        {
            discard;
        }
    }
    
    // SOLID triangles and pixels passing curve test are rendered white
    return float4(1.0, 1.0, 1.0, 1.0);
}

