// GlyphData.h
// GPU-compatible data structures for glyph outline information
// 
// IMPORTANT: These are NOT renderable triangles!
// They are ANALYSIS DATA that the mesh shader will use to generate geometry.

#pragma once

#include <cstdint>
#include <d3d12.h>
#include <wrl/client.h>
#include <vector>

using Microsoft::WRL::ComPtr;

// GPU-side segment representation
// Must match the HLSL structure exactly
struct GpuOutlineSegment
{
    float p0[2];        // Start point
    float p1[2];        // End point or control point
    float p2[2];        // End point for quadratic curves
    uint32_t flags;     // Segment type and convex/concave classification
    uint32_t contourId; // Which contour this segment belongs to
};

// GPU-side glyph header
// Contains metadata about the glyph (NOT geometry!)
struct GpuGlyphHeader
{
    uint32_t segmentStart;   // Index into segment buffer
    uint32_t segmentCount;   // Number of segments in this glyph
    uint32_t contourCount;   // Number of contours
    uint32_t flags;          // Additional glyph flags
    float boundingBox[4];    // minX, minY, maxX, maxY
    float advanceWidth;      // Horizontal advance
    float padding[3];        // Alignment padding
};

// GPU-side string/word data
struct GpuWordData
{
    uint32_t glyphCount;     // Number of glyphs in the word
    uint32_t glyphIndices[32]; // Indices into glyph header buffer (max 32 chars)
    float positions[32][2];  // Position of each glyph
};

// Manager class for GPU glyph data
class GlyphDataManager
{
public:
    GlyphDataManager() = default;
    ~GlyphDataManager() = default;

    // Initialize with D3D12 device
    bool Initialize(ID3D12Device* device);

    // Upload analyzed glyph data to GPU
    // This uploads ANALYSIS data, not geometry!
    bool UploadGlyphData(
        ID3D12Device* device,
        ID3D12GraphicsCommandList* cmdList,
        const std::vector<GpuGlyphHeader>& headers,
        const std::vector<GpuOutlineSegment>& segments);

    // Prepare word for rendering
    bool PrepareWord(
        ID3D12Device* device,
        ID3D12GraphicsCommandList* cmdList,
        const std::wstring& text,
        const std::vector<uint32_t>& glyphMapping);

    // Get resource for binding
    ID3D12Resource* GetGlyphHeaderBuffer() const { return m_glyphHeaderBuffer.Get(); }
    ID3D12Resource* GetSegmentBuffer() const { return m_segmentBuffer.Get(); }
    ID3D12Resource* GetWordDataBuffer() const { return m_wordDataBuffer.Get(); }

    // Get SRV descriptor heap
    ID3D12DescriptorHeap* GetSRVHeap() const { return m_srvHeap.Get(); }

    // Get counts
    uint32_t GetTotalSegmentCount() const { return m_totalSegmentCount; }
    uint32_t GetGlyphCount() const { return m_glyphCount; }

private:
    ComPtr<ID3D12Resource> m_glyphHeaderBuffer;
    ComPtr<ID3D12Resource> m_segmentBuffer;
    ComPtr<ID3D12Resource> m_wordDataBuffer;
    ComPtr<ID3D12Resource> m_uploadBuffer;
    
    ComPtr<ID3D12DescriptorHeap> m_srvHeap;
    
    uint32_t m_totalSegmentCount = 0;
    uint32_t m_glyphCount = 0;
};

