#include "D3D12Context.h"
#include <d3d12shader.h>
#include <stdexcept>
#include <string>
#include <vector>

#pragma comment(lib, "d3d12.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "dxguid.lib")

// Forward declarations
extern "C" HRESULT __stdcall D3DCreateBlob(SIZE_T Size, ID3DBlob** ppBlob);

// D3D12 Helper structures for pipeline state stream
struct CD3DX12_PIPELINE_STATE_STREAM_ROOT_SIGNATURE {
    CD3DX12_PIPELINE_STATE_STREAM_ROOT_SIGNATURE() = default;
    CD3DX12_PIPELINE_STATE_STREAM_ROOT_SIGNATURE(ID3D12RootSignature* p) : pRootSignature(p) {}
    CD3DX12_PIPELINE_STATE_STREAM_ROOT_SIGNATURE& operator=(ID3D12RootSignature* p) { pRootSignature = p; return *this; }
    D3D12_PIPELINE_STATE_SUBOBJECT_TYPE type = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_ROOT_SIGNATURE;
    ID3D12RootSignature* pRootSignature = nullptr;
};

struct CD3DX12_PIPELINE_STATE_STREAM_MS {
    CD3DX12_PIPELINE_STATE_STREAM_MS() = default;
    CD3DX12_PIPELINE_STATE_STREAM_MS(const D3D12_SHADER_BYTECODE& b) : shaderBytecode(b) {}
    D3D12_PIPELINE_STATE_SUBOBJECT_TYPE type = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_MS;
    D3D12_SHADER_BYTECODE shaderBytecode = {};
};

struct CD3DX12_PIPELINE_STATE_STREAM_PS {
    CD3DX12_PIPELINE_STATE_STREAM_PS() = default;
    CD3DX12_PIPELINE_STATE_STREAM_PS(const D3D12_SHADER_BYTECODE& b) : shaderBytecode(b) {}
    D3D12_PIPELINE_STATE_SUBOBJECT_TYPE type = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_PS;
    D3D12_SHADER_BYTECODE shaderBytecode = {};
};

struct CD3DX12_PIPELINE_STATE_STREAM_RENDER_TARGET_FORMATS {
    CD3DX12_PIPELINE_STATE_STREAM_RENDER_TARGET_FORMATS() = default;
    CD3DX12_PIPELINE_STATE_STREAM_RENDER_TARGET_FORMATS(const D3D12_RT_FORMAT_ARRAY& f) : formats(f) {}
    D3D12_PIPELINE_STATE_SUBOBJECT_TYPE type = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_RENDER_TARGET_FORMATS;
    D3D12_RT_FORMAT_ARRAY formats = {};
};

struct CD3DX12_PIPELINE_STATE_STREAM_RASTERIZER {
    CD3DX12_PIPELINE_STATE_STREAM_RASTERIZER() = default;
    CD3DX12_PIPELINE_STATE_STREAM_RASTERIZER(const D3D12_RASTERIZER_DESC& r) : rasterizer(r) {}
    D3D12_PIPELINE_STATE_SUBOBJECT_TYPE type = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_RASTERIZER;
    D3D12_RASTERIZER_DESC rasterizer = {};
};

struct CD3DX12_PIPELINE_STATE_STREAM_BLEND_DESC {
    CD3DX12_PIPELINE_STATE_STREAM_BLEND_DESC() = default;
    CD3DX12_PIPELINE_STATE_STREAM_BLEND_DESC(const D3D12_BLEND_DESC& b) : blend(b) {}
    D3D12_PIPELINE_STATE_SUBOBJECT_TYPE type = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_BLEND;
    D3D12_BLEND_DESC blend = {};
};

// Helper functions for default descriptors
inline D3D12_RASTERIZER_DESC GetDefaultRasterizerDesc() {
    D3D12_RASTERIZER_DESC desc = {};
    desc.FillMode = D3D12_FILL_MODE_SOLID;
    desc.CullMode = D3D12_CULL_MODE_BACK;
    desc.FrontCounterClockwise = FALSE;
    desc.DepthBias = D3D12_DEFAULT_DEPTH_BIAS;
    desc.DepthBiasClamp = D3D12_DEFAULT_DEPTH_BIAS_CLAMP;
    desc.SlopeScaledDepthBias = D3D12_DEFAULT_SLOPE_SCALED_DEPTH_BIAS;
    desc.DepthClipEnable = TRUE;
    desc.MultisampleEnable = FALSE;
    desc.AntialiasedLineEnable = FALSE;
    desc.ForcedSampleCount = 0;
    desc.ConservativeRaster = D3D12_CONSERVATIVE_RASTERIZATION_MODE_OFF;
    return desc;
}

inline D3D12_BLEND_DESC GetDefaultBlendDesc() {
    D3D12_BLEND_DESC desc = {};
    desc.AlphaToCoverageEnable = FALSE;
    desc.IndependentBlendEnable = FALSE;
    const D3D12_RENDER_TARGET_BLEND_DESC defaultRenderTargetBlendDesc = {
        FALSE, FALSE,
        D3D12_BLEND_ONE, D3D12_BLEND_ZERO, D3D12_BLEND_OP_ADD,
        D3D12_BLEND_ONE, D3D12_BLEND_ZERO, D3D12_BLEND_OP_ADD,
        D3D12_LOGIC_OP_NOOP,
        D3D12_COLOR_WRITE_ENABLE_ALL,
    };
    for (UINT i = 0; i < D3D12_SIMULTANEOUS_RENDER_TARGET_COUNT; ++i)
        desc.RenderTarget[i] = defaultRenderTargetBlendDesc;
    return desc;
}

// Helper for COM errors
#define CHECK_HR(hr, msg) if (FAILED(hr)) { \
    char errorMsg[512]; \
    sprintf_s(errorMsg, "%s (HRESULT: 0x%08X)", msg, hr); \
    Log(errorMsg, true); \
    MessageBoxA(nullptr, errorMsg, "Error", MB_OK | MB_ICONERROR); \
    return false; \
}

D3D12Context::D3D12Context()
    : m_frameIndex(0)
    , m_rtvDescriptorSize(0)
    , m_fenceEvent(nullptr)
    , m_width(0)
    , m_height(0)
{
    for (uint32_t i = 0; i < FRAME_COUNT; ++i)
    {
        m_fenceValues[i] = 0;
    }
}

D3D12Context::~D3D12Context()
{
    Shutdown();
}

bool D3D12Context::Initialize(HWND hwnd, uint32_t width, uint32_t height)
{
    m_width = width;
    m_height = height;

    Log("D3D12Context::Initialize - Starting DirectX 12 initialization");

#ifdef _DEBUG
    // Enable debug layer
    Log("Enabling D3D12 debug layer...");
    ComPtr<ID3D12Debug> debugController;
    if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debugController))))
    {
        debugController->EnableDebugLayer();
        Log("D3D12 debug layer enabled");
    }
    else
    {
        Log("D3D12 debug layer not available (non-critical)", false);
    }
#endif

    Log("Creating D3D12 device...");
    if (!CreateDevice()) return false;
    
    Log("Checking mesh shader support...");
    if (!CheckMeshShaderSupport()) return false;
    
    Log("Creating command queue...");
    if (!CreateCommandQueue()) return false;
    
    Log("Creating swap chain...");
    if (!CreateSwapChain(hwnd)) return false;
    
    Log("Creating render target views...");
    if (!CreateRenderTargetViews()) return false;
    
    Log("Creating command allocators...");
    if (!CreateCommandAllocators()) return false;
    
    Log("Creating command list...");
    if (!CreateCommandList()) return false;
    
    Log("Creating synchronization objects...");
    if (!CreateSynchronizationObjects()) return false;
    
    Log("Creating root signature...");
    if (!CreateRootSignature()) return false;
    
    Log("Creating pipeline state (compiling shaders)...");
    if (!CreatePipelineState()) return false;

    Log("D3D12Context::Initialize - SUCCESS!");
    return true;
}

void D3D12Context::Shutdown()
{
    WaitForGPU();
    
    if (m_fenceEvent)
    {
        CloseHandle(m_fenceEvent);
        m_fenceEvent = nullptr;
    }
}

bool D3D12Context::CreateDevice()
{
    ComPtr<IDXGIFactory4> factory;
    HRESULT hr = CreateDXGIFactory2(0, IID_PPV_ARGS(&factory));
    CHECK_HR(hr, "Failed to create DXGI factory");

    // Try to create device with hardware adapter
    ComPtr<IDXGIAdapter1> adapter;
    for (UINT i = 0; factory->EnumAdapters1(i, &adapter) != DXGI_ERROR_NOT_FOUND; ++i)
    {
        DXGI_ADAPTER_DESC1 desc;
        adapter->GetDesc1(&desc);

        if (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)
            continue;

        hr = D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_12_1, IID_PPV_ARGS(&m_device));
        if (SUCCEEDED(hr))
            break;
    }

    CHECK_HR(hr, "Failed to create D3D12 device. Make sure your GPU supports DirectX 12 Ultimate.");

    return true;
}

bool D3D12Context::CheckMeshShaderSupport()
{
    Log("Querying D3D12_FEATURE_D3D12_OPTIONS7...");
    D3D12_FEATURE_DATA_D3D12_OPTIONS7 features = {};
    HRESULT hr = m_device->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS7, &features, sizeof(features));
    
    if (FAILED(hr))
    {
        char msg[256];
        sprintf_s(msg, "Failed to query mesh shader support (HRESULT: 0x%08X)", hr);
        Log(msg, true);
        MessageBoxA(nullptr, msg, "Feature Query Failed", MB_OK | MB_ICONERROR);
        return false;
    }
    
    Log(std::string("Mesh Shader Tier: ") + std::to_string((int)features.MeshShaderTier));
    
    if (features.MeshShaderTier == D3D12_MESH_SHADER_TIER_NOT_SUPPORTED)
    {
        Log("Mesh shaders are NOT SUPPORTED on this GPU!", true);
        MessageBoxA(nullptr, 
            "Mesh Shaders are not supported on this GPU.\n\n"
            "Requirements:\n"
            "- DirectX 12 Ultimate compatible GPU\n"
            "- NVIDIA RTX series or AMD RDNA2+ recommended\n\n"
            "Check MeshShaderFontDemo.log for details.",
            "Mesh Shader Support Required", 
            MB_OK | MB_ICONERROR);
        return false;
    }

    Log("Mesh shaders are SUPPORTED!");
    return true;
}

bool D3D12Context::CreateCommandQueue()
{
    D3D12_COMMAND_QUEUE_DESC desc = {};
    desc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    desc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;

    HRESULT hr = m_device->CreateCommandQueue(&desc, IID_PPV_ARGS(&m_commandQueue));
    CHECK_HR(hr, "Failed to create command queue");

    return true;
}

bool D3D12Context::CreateSwapChain(HWND hwnd)
{
    ComPtr<IDXGIFactory4> factory;
    HRESULT hr = CreateDXGIFactory2(0, IID_PPV_ARGS(&factory));
    CHECK_HR(hr, "Failed to create DXGI factory");

    DXGI_SWAP_CHAIN_DESC1 desc = {};
    desc.Width = m_width;
    desc.Height = m_height;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.BufferCount = FRAME_COUNT;
    desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;

    ComPtr<IDXGISwapChain1> swapChain1;
    hr = factory->CreateSwapChainForHwnd(m_commandQueue.Get(), hwnd, &desc, nullptr, nullptr, &swapChain1);
    CHECK_HR(hr, "Failed to create swap chain");

    hr = swapChain1.As(&m_swapChain);
    CHECK_HR(hr, "Failed to get swap chain interface");

    m_frameIndex = m_swapChain->GetCurrentBackBufferIndex();

    return true;
}

bool D3D12Context::CreateRenderTargetViews()
{
    D3D12_DESCRIPTOR_HEAP_DESC desc = {};
    desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
    desc.NumDescriptors = FRAME_COUNT;

    HRESULT hr = m_device->CreateDescriptorHeap(&desc, IID_PPV_ARGS(&m_rtvHeap));
    CHECK_HR(hr, "Failed to create RTV heap");

    m_rtvDescriptorSize = m_device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

    D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle = m_rtvHeap->GetCPUDescriptorHandleForHeapStart();

    for (uint32_t i = 0; i < FRAME_COUNT; ++i)
    {
        hr = m_swapChain->GetBuffer(i, IID_PPV_ARGS(&m_renderTargets[i]));
        CHECK_HR(hr, "Failed to get swap chain buffer");

        m_device->CreateRenderTargetView(m_renderTargets[i].Get(), nullptr, rtvHandle);
        rtvHandle.ptr += m_rtvDescriptorSize;
    }

    return true;
}

bool D3D12Context::CreateCommandAllocators()
{
    for (uint32_t i = 0; i < FRAME_COUNT; ++i)
    {
        HRESULT hr = m_device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&m_commandAllocators[i]));
        CHECK_HR(hr, "Failed to create command allocator");
    }

    return true;
}

bool D3D12Context::CreateCommandList()
{
    HRESULT hr = m_device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, 
        m_commandAllocators[m_frameIndex].Get(), nullptr, IID_PPV_ARGS(&m_commandList));
    CHECK_HR(hr, "Failed to create command list");

    // Command lists are created in recording state, close it for now
    m_commandList->Close();

    return true;
}

bool D3D12Context::CreateSynchronizationObjects()
{
    HRESULT hr = m_device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&m_fence));
    CHECK_HR(hr, "Failed to create fence");

    m_fenceEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);
    if (m_fenceEvent == nullptr)
    {
        MessageBoxA(nullptr, "Failed to create fence event", "Error", MB_OK | MB_ICONERROR);
        return false;
    }

    for (uint32_t i = 0; i < FRAME_COUNT; ++i)
    {
        m_fenceValues[i] = 0;
    }

    return true;
}

bool D3D12Context::CreateRootSignature()
{
    // Empty root signature - we're not using any resources
    D3D12_ROOT_SIGNATURE_DESC desc = {};
    desc.Flags = D3D12_ROOT_SIGNATURE_FLAG_NONE;

    ComPtr<ID3DBlob> signature;
    ComPtr<ID3DBlob> error;
    HRESULT hr = D3D12SerializeRootSignature(&desc, D3D_ROOT_SIGNATURE_VERSION_1, &signature, &error);
    
    if (FAILED(hr))
    {
        if (error)
        {
            OutputDebugStringA((char*)error->GetBufferPointer());
        }
        MessageBoxA(nullptr, "Failed to serialize root signature", "Error", MB_OK | MB_ICONERROR);
        return false;
    }

    hr = m_device->CreateRootSignature(0, signature->GetBufferPointer(), signature->GetBufferSize(), IID_PPV_ARGS(&m_rootSignature));
    CHECK_HR(hr, "Failed to create root signature");

    return true;
}

// DXC interfaces (minimal definitions)
struct __declspec(uuid("8BA5FB08-5195-40e2-AC58-0D989C3A0102")) IDxcBlob : public IUnknown {
    virtual LPVOID STDMETHODCALLTYPE GetBufferPointer() = 0;
    virtual SIZE_T STDMETHODCALLTYPE GetBufferSize() = 0;
};

struct __declspec(uuid("7241d424-2646-4191-97c0-98e96e42fc68")) IDxcBlobEncoding : public IDxcBlob {
};

struct IDxcOperationResult : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE GetStatus(HRESULT* pStatus) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetResult(IDxcBlob** ppResult) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetErrorBuffer(IDxcBlobEncoding** ppErrors) = 0;
};

struct IDxcIncludeHandler : public IUnknown {};

struct IDxcCompiler : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE Compile(
        IDxcBlob* pSource,
        LPCWSTR pSourceName,
        LPCWSTR pEntryPoint,
        LPCWSTR pTargetProfile,
        LPCWSTR* pArguments,
        UINT32 argCount,
        const void* pDefines,
        UINT32 defineCount,
        IDxcIncludeHandler* pIncludeHandler,
        IDxcOperationResult** ppResult) = 0;
};

struct IDxcLibrary : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE CreateBlobFromFile(
        LPCWSTR pFileName,
        UINT32* pCodePage,
        IDxcBlobEncoding** ppBlobEncoding) = 0;
    virtual HRESULT STDMETHODCALLTYPE CreateBlobWithEncodingFromPinned(
        LPCVOID pText,
        UINT32 size,
        UINT32 codePage,
        IDxcBlobEncoding** ppBlobEncoding) = 0;
};

// CLSID_DxcLibrary {6245d6af-66e0-48fd-80b4-4d271796748c}
static const GUID CLSID_DxcLibrary = {
    0x6245d6af, 0x66e0, 0x48fd, {0x80, 0xb4, 0x4d, 0x27, 0x17, 0x96, 0x74, 0x8c}
};

// CLSID_DxcCompiler {73e22d93-e6ce-47f3-b5bf-f0664f39c1b0}
static const GUID CLSID_DxcCompiler = {
    0x73e22d93, 0xe6ce, 0x47f3, {0xb5, 0xbf, 0xf0, 0x66, 0x4f, 0x39, 0xc1, 0xb0}
};

// IID_IDxcCompiler {8c210bf3-011f-4422-8d70-6f9acb8db617}
static const GUID IID_IDxcCompiler = {
    0x8c210bf3, 0x011f, 0x4422, {0x8d, 0x70, 0x6f, 0x9a, 0xcb, 0x8d, 0xb6, 0x17}
};

// IID_IDxcLibrary {e5204dc7-d18c-4c10-9319-ef64ca008db4}
static const GUID IID_IDxcLibrary = {
    0xe5204dc7, 0xd18c, 0x4c10, {0x93, 0x19, 0xef, 0x64, 0xca, 0x00, 0x8d, 0xb4}
};

ComPtr<ID3DBlob> D3D12Context::CompileShader(const wchar_t* filename, const wchar_t* target)
{
    char logMsg[512];
    sprintf_s(logMsg, "Compiling shader: %S (target: %S)", filename, target);
    Log(logMsg);
    
    // FIRST: Try to load pre-compiled shader (.cso file)
    std::wstring csoFilename = filename;
    size_t lastDot = csoFilename.find_last_of(L'.');
    if (lastDot != std::wstring::npos)
    {
        csoFilename = csoFilename.substr(0, lastDot) + L".cso";
    }
    
    sprintf_s(logMsg, "Checking for pre-compiled shader: %S", csoFilename.c_str());
    Log(logMsg);
    
    HANDLE hFile = CreateFileW(csoFilename.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hFile != INVALID_HANDLE_VALUE)
    {
        Log("Pre-compiled shader found! Loading...");
        DWORD fileSize = GetFileSize(hFile, nullptr);
        
        ComPtr<ID3DBlob> blob;
        if (SUCCEEDED(D3DCreateBlob(fileSize, &blob)))
        {
            DWORD bytesRead;
            if (ReadFile(hFile, blob->GetBufferPointer(), fileSize, &bytesRead, nullptr))
            {
                CloseHandle(hFile);
                sprintf_s(logMsg, "Pre-compiled shader loaded successfully! Size: %d bytes", fileSize);
                Log(logMsg);
                return blob;
            }
        }
        CloseHandle(hFile);
    }
    
    Log("Pre-compiled shader not found, attempting runtime compilation...");
    
    // SECOND: Try runtime compilation with DXC
    Log("Loading dxcompiler.dll...");
    HMODULE dxcompiler = LoadLibraryW(L"dxcompiler.dll");
    if (!dxcompiler)
    {
        Log("Failed to load dxcompiler.dll", true);
        MessageBoxA(nullptr, 
            "dxcompiler.dll not found AND no pre-compiled shaders available.\n\n"
            "Option 1: Place dxcompiler.dll and dxil.dll in the executable directory\n"
            "Option 2: Pre-compile shaders using compile_shaders.bat\n\n"
            "See documentation for details.",
            "Missing Shader Compiler", 
            MB_OK | MB_ICONERROR);
        return nullptr;
    }
    Log("dxcompiler.dll loaded successfully");

    typedef HRESULT(__stdcall* DxcCreateInstanceProc)(REFCLSID rclsid, REFIID riid, LPVOID* ppv);
    DxcCreateInstanceProc DxcCreateInstance = (DxcCreateInstanceProc)GetProcAddress(dxcompiler, "DxcCreateInstance");
    if (!DxcCreateInstance)
    {
        Log("Failed to get DxcCreateInstance export from dxcompiler.dll", true);
        MessageBoxA(nullptr, "Failed to get DxcCreateInstance from dxcompiler.dll", "Error", MB_OK | MB_ICONERROR);
        return nullptr;
    }
    Log("DxcCreateInstance function found");

    ComPtr<IDxcCompiler> compiler;
    
    Log("Creating IDxcCompiler instance...");
    HRESULT hr = DxcCreateInstance(CLSID_DxcCompiler, IID_IDxcCompiler, (void**)&compiler);
    if (FAILED(hr))
    {
        char msg[256];
        sprintf_s(msg, "Failed to create DXC compiler instance (HRESULT: 0x%08X).\n\nConsider using pre-compiled shaders instead (see compile_shaders.bat)", hr);
        Log(msg, true);
        MessageBoxA(nullptr, msg, "Error", MB_OK | MB_ICONERROR);
        return nullptr;
    }
    Log("IDxcCompiler created successfully");

    // Load shader source file manually
    sprintf_s(logMsg, "Loading shader file: %S", filename);
    Log(logMsg);
    
    hFile = CreateFileW(filename, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hFile == INVALID_HANDLE_VALUE)
    {
        DWORD error = GetLastError();
        sprintf_s(logMsg, "Failed to open shader file (Error: %d)", error);
        Log(logMsg, true);
        
        std::wstring msg = L"Failed to open shader file: ";
        msg += filename;
        MessageBoxW(nullptr, msg.c_str(), L"Error", MB_OK | MB_ICONERROR);
        return nullptr;
    }

    DWORD fileSize = GetFileSize(hFile, nullptr);
    sprintf_s(logMsg, "Shader file size: %d bytes", fileSize);
    Log(logMsg);
    
    std::vector<char> sourceCode(fileSize + 1);
    DWORD bytesRead;
    if (!ReadFile(hFile, sourceCode.data(), fileSize, &bytesRead, nullptr))
    {
        CloseHandle(hFile);
        Log("Failed to read shader file", true);
        MessageBoxA(nullptr, "Failed to read shader file", "Error", MB_OK | MB_ICONERROR);
        return nullptr;
    }
    CloseHandle(hFile);
    sourceCode[fileSize] = 0;
    Log("Shader file loaded successfully");

    // Create a blob from the loaded source
    Log("Creating source blob...");
    ComPtr<IDxcBlobEncoding> sourceBlob;
    ComPtr<IDxcLibrary> library;
    
    hr = DxcCreateInstance(CLSID_DxcLibrary, IID_IDxcLibrary, (void**)&library);
    if (SUCCEEDED(hr) && library)
    {
        Log("IDxcLibrary created, using CreateBlobWithEncodingFromPinned");
        hr = library->CreateBlobWithEncodingFromPinned(sourceCode.data(), fileSize, CP_UTF8, &sourceBlob);
    }
    
    // If library creation failed, create blob manually
    if (FAILED(hr) || !sourceBlob)
    {
        Log("Using fallback SimpleDxcBlob");
        // Fallback: create a simple blob wrapper
        struct SimpleDxcBlob : public IDxcBlobEncoding
        {
            std::vector<char> data;
            ULONG refCount = 1;
            
            SimpleDxcBlob(const char* src, size_t len) : data(src, src + len) {}
            
            HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppvObject) override {
                if (riid == __uuidof(IUnknown) || riid == __uuidof(IDxcBlob) || riid == __uuidof(IDxcBlobEncoding)) {
                    *ppvObject = this;
                    AddRef();
                    return S_OK;
                }
                return E_NOINTERFACE;
            }
            ULONG STDMETHODCALLTYPE AddRef() override { return ++refCount; }
            ULONG STDMETHODCALLTYPE Release() override { 
                ULONG rc = --refCount; 
                if (rc == 0) delete this; 
                return rc; 
            }
            LPVOID STDMETHODCALLTYPE GetBufferPointer() override { return data.data(); }
            SIZE_T STDMETHODCALLTYPE GetBufferSize() override { return data.size(); }
        };
        
        sourceBlob = new SimpleDxcBlob(sourceCode.data(), fileSize);
    }
    Log("Source blob created");

    // Compile
    Log("Compiling shader with DXC...");
    Log("WARNING: If the application hangs here, press Ctrl+C and use compile_shaders.bat to pre-compile shaders");
    
    ComPtr<IDxcOperationResult> result;
    hr = compiler->Compile(
        sourceBlob.Get(),
        filename,
        L"main",
        target,
        nullptr, 0,  // arguments
        nullptr, 0,  // defines
        nullptr,     // include handler
        &result
    );

    if (FAILED(hr))
    {
        sprintf_s(logMsg, "Shader compilation failed (HRESULT: 0x%08X)", hr);
        Log(logMsg, true);
        Log("TIP: Use compile_shaders.bat to pre-compile shaders instead of runtime compilation");
        MessageBoxA(nullptr, "Failed to compile shader\n\nTry using pre-compiled shaders (compile_shaders.bat)", "Error", MB_OK | MB_ICONERROR);
        return nullptr;
    }

    // Check compilation status
    Log("Checking compilation status...");
    HRESULT status;
    result->GetStatus(&status);
    if (FAILED(status))
    {
        sprintf_s(logMsg, "Shader compilation status failed (HRESULT: 0x%08X)", status);
        Log(logMsg, true);
        
        ComPtr<IDxcBlobEncoding> errors;
        result->GetErrorBuffer(&errors);
        if (errors && errors->GetBufferSize() > 0)
        {
            std::string errorText((char*)errors->GetBufferPointer(), errors->GetBufferSize());
            Log("Shader compilation errors:", true);
            Log(errorText, true);
            MessageBoxA(nullptr, (char*)errors->GetBufferPointer(), "Shader Compilation Error", MB_OK | MB_ICONERROR);
        }
        else
        {
            Log("Shader compilation failed with unknown error", true);
            MessageBoxA(nullptr, "Shader compilation failed with unknown error", "Error", MB_OK | MB_ICONERROR);
        }
        return nullptr;
    }

    // Get compiled shader blob
    Log("Getting compiled shader blob...");
    ComPtr<IDxcBlob> shaderBlob;
    result->GetResult(&shaderBlob);

    // Convert to ID3DBlob
    Log("Converting to ID3DBlob...");
    ComPtr<ID3DBlob> d3dBlob;
    D3DCreateBlob(shaderBlob->GetBufferSize(), &d3dBlob);
    memcpy(d3dBlob->GetBufferPointer(), shaderBlob->GetBufferPointer(), shaderBlob->GetBufferSize());

    sprintf_s(logMsg, "Shader compiled successfully! Size: %zu bytes", shaderBlob->GetBufferSize());
    Log(logMsg);
    
    return d3dBlob;
}

bool D3D12Context::CreatePipelineState()
{
    // Compile shaders
    auto meshShader = CompileShader(L"shaders/MeshShader.hlsl", L"ms_6_5");
    if (!meshShader) return false;

    auto pixelShader = CompileShader(L"shaders/PixelShader.hlsl", L"ps_6_5");
    if (!pixelShader) return false;

    // Create mesh shader pipeline state
    struct PSO_STREAM
    {
        CD3DX12_PIPELINE_STATE_STREAM_ROOT_SIGNATURE RootSignature;
        CD3DX12_PIPELINE_STATE_STREAM_MS MS;
        CD3DX12_PIPELINE_STATE_STREAM_PS PS;
        CD3DX12_PIPELINE_STATE_STREAM_RENDER_TARGET_FORMATS RTVFormats;
        CD3DX12_PIPELINE_STATE_STREAM_RASTERIZER Rasterizer;
        CD3DX12_PIPELINE_STATE_STREAM_BLEND_DESC Blend;
    } psoStream;

    psoStream.RootSignature = m_rootSignature.Get();
    
    D3D12_SHADER_BYTECODE meshShaderBytecode = {};
    meshShaderBytecode.pShaderBytecode = meshShader->GetBufferPointer();
    meshShaderBytecode.BytecodeLength = meshShader->GetBufferSize();
    psoStream.MS = meshShaderBytecode;
    
    D3D12_SHADER_BYTECODE pixelShaderBytecode = {};
    pixelShaderBytecode.pShaderBytecode = pixelShader->GetBufferPointer();
    pixelShaderBytecode.BytecodeLength = pixelShader->GetBufferSize();
    psoStream.PS = pixelShaderBytecode;

    D3D12_RT_FORMAT_ARRAY rtvFormats = {};
    rtvFormats.NumRenderTargets = 1;
    rtvFormats.RTFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
    psoStream.RTVFormats = rtvFormats;

    D3D12_RASTERIZER_DESC rasterizerDesc = GetDefaultRasterizerDesc();
    rasterizerDesc.CullMode = D3D12_CULL_MODE_NONE;
    psoStream.Rasterizer = rasterizerDesc;

    // Enable alpha blending
    D3D12_BLEND_DESC blendDesc = GetDefaultBlendDesc();
    blendDesc.RenderTarget[0].BlendEnable = TRUE;
    blendDesc.RenderTarget[0].SrcBlend = D3D12_BLEND_SRC_ALPHA;
    blendDesc.RenderTarget[0].DestBlend = D3D12_BLEND_INV_SRC_ALPHA;
    blendDesc.RenderTarget[0].BlendOp = D3D12_BLEND_OP_ADD;
    blendDesc.RenderTarget[0].SrcBlendAlpha = D3D12_BLEND_ONE;
    blendDesc.RenderTarget[0].DestBlendAlpha = D3D12_BLEND_ZERO;
    blendDesc.RenderTarget[0].BlendOpAlpha = D3D12_BLEND_OP_ADD;
    psoStream.Blend = blendDesc;

    D3D12_PIPELINE_STATE_STREAM_DESC streamDesc = {};
    streamDesc.pPipelineStateSubobjectStream = &psoStream;
    streamDesc.SizeInBytes = sizeof(psoStream);

    HRESULT hr = m_device->CreatePipelineState(&streamDesc, IID_PPV_ARGS(&m_pipelineState));
    CHECK_HR(hr, "Failed to create pipeline state");

    return true;
}

void D3D12Context::BeginFrame()
{
    // Wait for previous frame to finish
    const uint64_t fenceValue = m_fenceValues[m_frameIndex];
    if (m_fence->GetCompletedValue() < fenceValue)
    {
        m_fence->SetEventOnCompletion(fenceValue, m_fenceEvent);
        WaitForSingleObject(m_fenceEvent, INFINITE);
    }

    // Reset allocator and list
    m_commandAllocators[m_frameIndex]->Reset();
    m_commandList->Reset(m_commandAllocators[m_frameIndex].Get(), m_pipelineState.Get());
}

void D3D12Context::Render()
{
    // Transition to render target state
    D3D12_RESOURCE_BARRIER barrier = {};
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Transition.pResource = m_renderTargets[m_frameIndex].Get();
    barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT;
    barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;
    barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    m_commandList->ResourceBarrier(1, &barrier);

    // Clear render target
    D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle = m_rtvHeap->GetCPUDescriptorHandleForHeapStart();
    rtvHandle.ptr += m_frameIndex * m_rtvDescriptorSize;
    
    const float clearColor[] = { 0.1f, 0.1f, 0.15f, 1.0f };
    m_commandList->ClearRenderTargetView(rtvHandle, clearColor, 0, nullptr);

    // Set render target
    m_commandList->OMSetRenderTargets(1, &rtvHandle, FALSE, nullptr);

    // Set viewport and scissor
    D3D12_VIEWPORT viewport = {};
    viewport.Width = static_cast<float>(m_width);
    viewport.Height = static_cast<float>(m_height);
    viewport.MaxDepth = 1.0f;
    m_commandList->RSSetViewports(1, &viewport);

    D3D12_RECT scissorRect = {};
    scissorRect.right = m_width;
    scissorRect.bottom = m_height;
    m_commandList->RSSetScissorRects(1, &scissorRect);

    // Set pipeline state and root signature
    m_commandList->SetPipelineState(m_pipelineState.Get());
    m_commandList->SetGraphicsRootSignature(m_rootSignature.Get());

    // Dispatch mesh shader
    // We'll render "HELLO" - 5 letters
    // Each thread group handles one letter
    m_commandList->DispatchMesh(5, 1, 1);
}

void D3D12Context::EndFrame()
{
    // Transition to present state
    D3D12_RESOURCE_BARRIER barrier = {};
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Transition.pResource = m_renderTargets[m_frameIndex].Get();
    barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
    barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PRESENT;
    barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    m_commandList->ResourceBarrier(1, &barrier);

    // Close and execute command list
    m_commandList->Close();
    ID3D12CommandList* commandLists[] = { m_commandList.Get() };
    m_commandQueue->ExecuteCommandLists(1, commandLists);

    // Signal fence
    const uint64_t fenceValue = m_fenceValues[m_frameIndex] + 1;
    m_commandQueue->Signal(m_fence.Get(), fenceValue);
    m_fenceValues[m_frameIndex] = fenceValue;
}

void D3D12Context::Present()
{
    m_swapChain->Present(1, 0);
    m_frameIndex = m_swapChain->GetCurrentBackBufferIndex();
}

void D3D12Context::WaitForGPU()
{
    if (m_commandQueue && m_fence && m_fenceEvent)
    {
        const uint64_t fenceValue = m_fenceValues[m_frameIndex] + 1;
        m_commandQueue->Signal(m_fence.Get(), fenceValue);
        m_fenceValues[m_frameIndex] = fenceValue;

        m_fence->SetEventOnCompletion(fenceValue, m_fenceEvent);
        WaitForSingleObject(m_fenceEvent, INFINITE);
    }
}

