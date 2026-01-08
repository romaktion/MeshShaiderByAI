#pragma once
#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl/client.h>
#include <cstdint>
#include <string>
#include <fstream>

using Microsoft::WRL::ComPtr;

// External log function
extern void Log(const std::string& message, bool isError = false);

class D3D12Context
{
public:
    D3D12Context();
    ~D3D12Context();

    bool Initialize(HWND hwnd, uint32_t width, uint32_t height);
    void Shutdown();
    
    bool CheckMeshShaderSupport();
    bool CreatePipelineState();
    
    void BeginFrame();
    void Render();
    void EndFrame();
    void Present();
    
    void WaitForGPU();

private:
    static constexpr uint32_t FRAME_COUNT = 2;
    
    // Core D3D12 objects
    ComPtr<ID3D12Device2> m_device;
    ComPtr<ID3D12CommandQueue> m_commandQueue;
    ComPtr<ID3D12CommandAllocator> m_commandAllocators[FRAME_COUNT];
    ComPtr<ID3D12GraphicsCommandList6> m_commandList;
    ComPtr<IDXGISwapChain4> m_swapChain;
    
    // Resources
    ComPtr<ID3D12Resource> m_renderTargets[FRAME_COUNT];
    ComPtr<ID3D12DescriptorHeap> m_rtvHeap;
    uint32_t m_rtvDescriptorSize;
    
    // Pipeline
    ComPtr<ID3D12RootSignature> m_rootSignature;
    ComPtr<ID3D12PipelineState> m_pipelineState;
    
    // Synchronization
    ComPtr<ID3D12Fence> m_fence;
    uint64_t m_fenceValues[FRAME_COUNT];
    HANDLE m_fenceEvent;
    
    // State
    uint32_t m_frameIndex;
    uint32_t m_width;
    uint32_t m_height;
    
    // Helper methods
    bool CreateDevice();
    bool CreateCommandQueue();
    bool CreateSwapChain(HWND hwnd);
    bool CreateRenderTargetViews();
    bool CreateCommandAllocators();
    bool CreateCommandList();
    bool CreateSynchronizationObjects();
    bool CreateRootSignature();
    
    ComPtr<ID3DBlob> CompileShader(const wchar_t* filename, const wchar_t* target);
};

