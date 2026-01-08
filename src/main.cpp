#include "D3D12Context.h"
#include <Windows.h>
#include <string>
#include <iostream>
#include <fstream>
#include <ctime>

// Window dimensions
constexpr uint32_t WINDOW_WIDTH = 1280;
constexpr uint32_t WINDOW_HEIGHT = 720;

// Global context
D3D12Context* g_context = nullptr;
bool g_running = true;

// Log file
std::ofstream g_logFile;

void Log(const std::string& message, bool isError)
{
    // Get timestamp
    time_t now = time(0);
    tm timeinfo;
    localtime_s(&timeinfo, &now);
    char timestamp[64];
    strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", &timeinfo);
    
    std::string prefix = isError ? "[ERROR] " : "[INFO]  ";
    std::string logMessage = std::string(timestamp) + " " + prefix + message;
    
    // Write to file
    if (g_logFile.is_open())
    {
        g_logFile << logMessage << std::endl;
        g_logFile.flush();
    }
    
    // Also write to console
    if (isError)
        std::cerr << logMessage << std::endl;
    else
        std::cout << logMessage << std::endl;
}

// Forward declarations
LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

int main(int argc, char* argv[])
{
    // Open log file
    g_logFile.open("MeshShaderFontDemo.log", std::ios::out | std::ios::trunc);
    if (!g_logFile.is_open())
    {
        std::cerr << "WARNING: Could not open log file" << std::endl;
    }
    
    Log("=================================================");
    Log("Mesh Shader Font Demo - Startup");
    Log("=================================================");
    Log("Application started");
    
    // Check if we're in the right directory
    char exePath[MAX_PATH];
    GetModuleFileNameA(nullptr, exePath, MAX_PATH);
    Log(std::string("Executable path: ") + exePath);
    
    // Get current directory
    char currentDir[MAX_PATH];
    GetCurrentDirectoryA(MAX_PATH, currentDir);
    Log(std::string("Current directory: ") + currentDir);

    HINSTANCE hInstance = GetModuleHandle(nullptr);
    
    // Check for DXC DLLs
    Log("Checking for required DLLs...");
    HMODULE dxcModule = LoadLibraryW(L"dxcompiler.dll");
    if (!dxcModule)
    {
        Log("dxcompiler.dll not found or failed to load!", true);
        Log("CRITICAL: Application cannot compile shaders without dxcompiler.dll", true);
        MessageBoxA(nullptr, 
            "dxcompiler.dll not found!\n\n"
            "Please copy dxcompiler.dll and dxil.dll to the same directory as the executable.\n"
            "Download from: https://github.com/microsoft/DirectXShaderCompiler/releases\n\n"
            "Check MeshShaderFontDemo.log for details.",
            "Missing DXC DLL", MB_OK | MB_ICONERROR);
        g_logFile.close();
        return 1;
    }
    else
    {
        Log("dxcompiler.dll loaded successfully");
        FreeLibrary(dxcModule);
    }
    
    HMODULE dxilModule = LoadLibraryW(L"dxil.dll");
    if (!dxilModule)
    {
        Log("dxil.dll not found or failed to load!", true);
        Log("CRITICAL: Application cannot run without dxil.dll", true);
        MessageBoxA(nullptr, 
            "dxil.dll not found!\n\n"
            "Please copy dxcompiler.dll and dxil.dll to the same directory as the executable.\n"
            "Download from: https://github.com/microsoft/DirectXShaderCompiler/releases\n\n"
            "Check MeshShaderFontDemo.log for details.",
            "Missing DXIL DLL", MB_OK | MB_ICONERROR);
        g_logFile.close();
        return 1;
    }
    else
    {
        Log("dxil.dll loaded successfully");
        FreeLibrary(dxilModule);
    }
    
    // Check for shader files
    Log("Checking for shader files...");
    WIN32_FIND_DATAA findData;
    HANDLE hFind = FindFirstFileA("shaders\\MeshShader.hlsl", &findData);
    if (hFind == INVALID_HANDLE_VALUE)
    {
        Log("shaders\\MeshShader.hlsl not found!", true);
        MessageBoxA(nullptr, 
            "Shader files not found!\n\n"
            "The 'shaders' folder must be in the same directory as the executable.\n\n"
            "Check MeshShaderFontDemo.log for details.",
            "Missing Shaders", MB_OK | MB_ICONERROR);
        g_logFile.close();
        return 1;
    }
    FindClose(hFind);
    Log("MeshShader.hlsl found");
    
    hFind = FindFirstFileA("shaders\\PixelShader.hlsl", &findData);
    if (hFind == INVALID_HANDLE_VALUE)
    {
        Log("shaders\\PixelShader.hlsl not found!", true);
        MessageBoxA(nullptr, 
            "Shader files not found!\n\n"
            "The 'shaders' folder must be in the same directory as the executable.\n\n"
            "Check MeshShaderFontDemo.log for details.",
            "Missing Shaders", MB_OK | MB_ICONERROR);
        g_logFile.close();
        return 1;
    }
    FindClose(hFind);
    Log("PixelShader.hlsl found");
    
    // Register window class
    Log("Registering window class...");
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(WNDCLASSEXW);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = L"MeshShaderFontDemo";

    if (!RegisterClassExW(&wc))
    {
        DWORD error = GetLastError();
        Log("Failed to register window class. Error code: " + std::to_string(error), true);
        MessageBoxA(nullptr, 
            "Failed to register window class!\n\n"
            "Check MeshShaderFontDemo.log for details.",
            "Error", MB_OK | MB_ICONERROR);
        g_logFile.close();
        return 1;
    }
    Log("Window class registered successfully");

    // Create window
    Log("Creating window...");
    RECT rect = { 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT };
    AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, FALSE);

    HWND hwnd = CreateWindowExW(
        0,
        wc.lpszClassName,
        L"Mesh Shader Font Rendering Demo",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        rect.right - rect.left, rect.bottom - rect.top,
        nullptr, nullptr, hInstance, nullptr
    );

    if (!hwnd)
    {
        DWORD error = GetLastError();
        Log("Failed to create window. Error code: " + std::to_string(error), true);
        MessageBoxA(nullptr, 
            "Failed to create window!\n\n"
            "Check MeshShaderFontDemo.log for details.",
            "Error", MB_OK | MB_ICONERROR);
        g_logFile.close();
        return 1;
    }

    Log("Window created successfully");
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);

    // Initialize D3D12
    Log("Initializing DirectX 12...");
    g_context = new D3D12Context();
    
    if (!g_context->Initialize(hwnd, WINDOW_WIDTH, WINDOW_HEIGHT))
    {
        Log("DirectX 12 initialization FAILED!", true);
        Log("", false);
        Log("Common causes:", false);
        Log("1. GPU doesn't support DirectX 12 Ultimate / Mesh Shaders", false);
        Log("2. Graphics drivers are outdated", false);
        Log("3. Shader compilation failed", false);
        Log("4. DirectX 12 device creation failed", false);
        
        MessageBoxA(nullptr,
            "DirectX 12 initialization failed!\n\n"
            "Possible causes:\n"
            "- GPU doesn't support DirectX 12 Ultimate / Mesh Shaders\n"
            "- Graphics drivers need updating\n"
            "- Shader compilation failed\n\n"
            "Check MeshShaderFontDemo.log for detailed error information.",
            "Initialization Failed", MB_OK | MB_ICONERROR);
        
        delete g_context;
        DestroyWindow(hwnd);
        g_logFile.close();
        return 1;
    }

    Log("DirectX 12 initialized successfully!");
    Log("Entering main rendering loop...");
    Log("Press ESC in the window to exit");

    // Main loop
    MSG msg = {};
    int frameCount = 0;
    while (g_running)
    {
        while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
            
            if (msg.message == WM_QUIT)
            {
                g_running = false;
            }
        }

        if (g_running)
        {
            // Render frame
            try
            {
                g_context->BeginFrame();
                g_context->Render();
                g_context->EndFrame();
                g_context->Present();
                
                frameCount++;
                if (frameCount == 1)
                {
                    Log("First frame rendered successfully!");
                }
            }
            catch (const std::exception& e)
            {
                Log(std::string("EXCEPTION during rendering: ") + e.what(), true);
                g_running = false;
            }
            catch (...)
            {
                Log("Unknown exception during rendering!", true);
                g_running = false;
            }
        }
    }

    Log("Shutting down...");
    Log("Total frames rendered: " + std::to_string(frameCount));
    
    // Cleanup
    delete g_context;

    Log("Application closed successfully");
    Log("=================================================");
    g_logFile.close();
    
    return 0;
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;

    case WM_KEYDOWN:
        if (wParam == VK_ESCAPE)
        {
            PostQuitMessage(0);
        }
        return 0;

    case WM_PAINT:
        ValidateRect(hwnd, nullptr);
        return 0;
    }

    return DefWindowProc(hwnd, msg, wParam, lParam);
}

