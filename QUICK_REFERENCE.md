# 🚀 MESH SHADER FONT DEMO - QUICK REFERENCE

## Build
```powershell
cmake -B build
cmake --build build --config Release
```

## Required DLLs
Place in `build\Release\`:
- dxcompiler.dll
- dxil.dll

Download: https://github.com/microsoft/DirectXShaderCompiler/releases

## Run
```powershell
cd build\Release
.\MeshShaderFontDemo.exe
```

## Key Files
| File | Purpose |
|------|---------|
| `src/main.cpp` | Window & main loop |
| `src/D3D12Context.cpp` | D3D12 rendering |
| `shaders/MeshShader.hlsl` | GPU glyph generation |
| `shaders/PixelShader.hlsl` | Color output |

## How It Works
```
CPU: DispatchMesh(5, 1, 1)
  ↓
GPU: 5 thread groups, each generates one letter
  Group 0 → H
  Group 1 → E  
  Group 2 → L
  Group 3 → L
  Group 4 → O
  ↓
Output: "HELLO" rendered without vertex buffers!
```

## Requirements
- Windows 10/11
- RTX 20+ / RX 6000+ / Arc GPU
- Visual Studio 2019/2022
- CMake 3.20+

## Customize Text
Edit `D3D12Context::Render()`:
```cpp
m_commandList->DispatchMesh(N, 1, 1);  // N = number of letters
```

Then add cases in `MeshShader.hlsl`:
```hlsl
if (letterIndex == 5) { /* Generate letter */ }
```

## Common Issues
| Error | Solution |
|-------|----------|
| "Mesh Shaders are not supported" | Upgrade GPU to RTX 20+, RX 6000+, or Arc |
| "dxcompiler.dll not found" | Copy dxcompiler.dll and dxil.dll to exe folder |
| "Failed to create DXC library instance" | Ensure both dxcompiler.dll AND dxil.dll are present |
| "Failed to get DxcCreateInstance" | Downloaded wrong DXC version - get latest release |
| Black screen | Update GPU drivers, enable Windows Developer Mode |
| Crash on startup | Try running as Administrator, check GPU compatibility |

## Press ESC to exit

---
**Full docs**: See README.md

