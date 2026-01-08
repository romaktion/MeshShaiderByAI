// GlyphData.cpp
// GPU buffer management for glyph outline data
//
// This uploads ANALYSIS DATA to the GPU.
// The mesh shader will generate final triangles from this data.

#include "GlyphData.h"
#include <cstring>

bool GlyphDataManager::Initialize(ID3D12Device* device)
{
    // Create SRV descriptor heap for shader access
    D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
    heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
    heapDesc.NumDescriptors = 4; // Headers, Segments, WordData, extra
    heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;

    HRESULT hr = device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&m_srvHeap));
    return SUCCEEDED(hr);
}

bool GlyphDataManager::UploadGlyphData(
    ID3D12Device* device,
    ID3D12GraphicsCommandList* cmdList,
    const std::vector<GpuGlyphHeader>& headers,
    const std::vector<GpuOutlineSegment>& segments)
{
    if (headers.empty()) return false;

    m_glyphCount = static_cast<uint32_t>(headers.size());
    m_totalSegmentCount = static_cast<uint32_t>(segments.size());

    // Create glyph header buffer
    {
        size_t bufferSize = headers.size() * sizeof(GpuGlyphHeader);
        
        D3D12_HEAP_PROPERTIES heapProps = {};
        heapProps.Type = D3D12_HEAP_TYPE_DEFAULT;

        D3D12_RESOURCE_DESC resourceDesc = {};
        resourceDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
        resourceDesc.Width = bufferSize;
        resourceDesc.Height = 1;
        resourceDesc.DepthOrArraySize = 1;
        resourceDesc.MipLevels = 1;
        resourceDesc.SampleDesc.Count = 1;
        resourceDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
        resourceDesc.Flags = D3D12_RESOURCE_FLAG_NONE;

        HRESULT hr = device->CreateCommittedResource(
            &heapProps,
            D3D12_HEAP_FLAG_NONE,
            &resourceDesc,
            D3D12_RESOURCE_STATE_COPY_DEST,
            nullptr,
            IID_PPV_ARGS(&m_glyphHeaderBuffer));
        
        if (FAILED(hr)) return false;

        // Create upload buffer
        heapProps.Type = D3D12_HEAP_TYPE_UPLOAD;
        ComPtr<ID3D12Resource> uploadBuffer;
        hr = device->CreateCommittedResource(
            &heapProps,
            D3D12_HEAP_FLAG_NONE,
            &resourceDesc,
            D3D12_RESOURCE_STATE_GENERIC_READ,
            nullptr,
            IID_PPV_ARGS(&uploadBuffer));
        
        if (FAILED(hr)) return false;

        // Copy data to upload buffer
        void* mappedData;
        uploadBuffer->Map(0, nullptr, &mappedData);
        memcpy(mappedData, headers.data(), bufferSize);
        uploadBuffer->Unmap(0, nullptr);

        // Copy to GPU buffer
        cmdList->CopyResource(m_glyphHeaderBuffer.Get(), uploadBuffer.Get());

        // Transition to shader resource
        D3D12_RESOURCE_BARRIER barrier = {};
        barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        barrier.Transition.pResource = m_glyphHeaderBuffer.Get();
        barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
        barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;
        barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        cmdList->ResourceBarrier(1, &barrier);
    }

    // Create segment buffer
    if (!segments.empty())
    {
        size_t bufferSize = segments.size() * sizeof(GpuOutlineSegment);
        
        D3D12_HEAP_PROPERTIES heapProps = {};
        heapProps.Type = D3D12_HEAP_TYPE_DEFAULT;

        D3D12_RESOURCE_DESC resourceDesc = {};
        resourceDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
        resourceDesc.Width = bufferSize;
        resourceDesc.Height = 1;
        resourceDesc.DepthOrArraySize = 1;
        resourceDesc.MipLevels = 1;
        resourceDesc.SampleDesc.Count = 1;
        resourceDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
        resourceDesc.Flags = D3D12_RESOURCE_FLAG_NONE;

        HRESULT hr = device->CreateCommittedResource(
            &heapProps,
            D3D12_HEAP_FLAG_NONE,
            &resourceDesc,
            D3D12_RESOURCE_STATE_COPY_DEST,
            nullptr,
            IID_PPV_ARGS(&m_segmentBuffer));
        
        if (FAILED(hr)) return false;

        // Create upload buffer
        heapProps.Type = D3D12_HEAP_TYPE_UPLOAD;
        ComPtr<ID3D12Resource> uploadBuffer;
        hr = device->CreateCommittedResource(
            &heapProps,
            D3D12_HEAP_FLAG_NONE,
            &resourceDesc,
            D3D12_RESOURCE_STATE_GENERIC_READ,
            nullptr,
            IID_PPV_ARGS(&uploadBuffer));
        
        if (FAILED(hr)) return false;

        // Copy data
        void* mappedData;
        uploadBuffer->Map(0, nullptr, &mappedData);
        memcpy(mappedData, segments.data(), bufferSize);
        uploadBuffer->Unmap(0, nullptr);

        cmdList->CopyResource(m_segmentBuffer.Get(), uploadBuffer.Get());

        D3D12_RESOURCE_BARRIER barrier = {};
        barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        barrier.Transition.pResource = m_segmentBuffer.Get();
        barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
        barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;
        barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        cmdList->ResourceBarrier(1, &barrier);
    }

    // Create SRVs
    UINT descriptorSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
    D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle = m_srvHeap->GetCPUDescriptorHandleForHeapStart();

    // Glyph headers SRV
    {
        D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
        srvDesc.Format = DXGI_FORMAT_UNKNOWN;
        srvDesc.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;
        srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
        srvDesc.Buffer.FirstElement = 0;
        srvDesc.Buffer.NumElements = static_cast<UINT>(headers.size());
        srvDesc.Buffer.StructureByteStride = sizeof(GpuGlyphHeader);
        device->CreateShaderResourceView(m_glyphHeaderBuffer.Get(), &srvDesc, cpuHandle);
        cpuHandle.ptr += descriptorSize;
    }

    // Segments SRV
    if (!segments.empty())
    {
        D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
        srvDesc.Format = DXGI_FORMAT_UNKNOWN;
        srvDesc.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;
        srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
        srvDesc.Buffer.FirstElement = 0;
        srvDesc.Buffer.NumElements = static_cast<UINT>(segments.size());
        srvDesc.Buffer.StructureByteStride = sizeof(GpuOutlineSegment);
        device->CreateShaderResourceView(m_segmentBuffer.Get(), &srvDesc, cpuHandle);
    }

    return true;
}

bool GlyphDataManager::PrepareWord(
    ID3D12Device* device,
    ID3D12GraphicsCommandList* cmdList,
    const std::wstring& text,
    const std::vector<uint32_t>& glyphMapping)
{
    GpuWordData wordData = {};
    wordData.glyphCount = static_cast<uint32_t>(text.length());
    
    float currentX = -0.7f; // Start position
    
    for (size_t i = 0; i < text.length() && i < 32; i++)
    {
        if (i < glyphMapping.size())
        {
            wordData.glyphIndices[i] = glyphMapping[i];
        }
        wordData.positions[i][0] = currentX;
        wordData.positions[i][1] = 0.0f;
        currentX += 0.25f; // Simple spacing
    }

    // Create or update word data buffer
    size_t bufferSize = sizeof(GpuWordData);
    
    D3D12_HEAP_PROPERTIES heapProps = {};
    heapProps.Type = D3D12_HEAP_TYPE_UPLOAD;

    D3D12_RESOURCE_DESC resourceDesc = {};
    resourceDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    resourceDesc.Width = bufferSize;
    resourceDesc.Height = 1;
    resourceDesc.DepthOrArraySize = 1;
    resourceDesc.MipLevels = 1;
    resourceDesc.SampleDesc.Count = 1;
    resourceDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

    if (!m_wordDataBuffer)
    {
        HRESULT hr = device->CreateCommittedResource(
            &heapProps,
            D3D12_HEAP_FLAG_NONE,
            &resourceDesc,
            D3D12_RESOURCE_STATE_GENERIC_READ,
            nullptr,
            IID_PPV_ARGS(&m_wordDataBuffer));
        
        if (FAILED(hr)) return false;
    }

    void* mappedData;
    m_wordDataBuffer->Map(0, nullptr, &mappedData);
    memcpy(mappedData, &wordData, bufferSize);
    m_wordDataBuffer->Unmap(0, nullptr);

    return true;
}

