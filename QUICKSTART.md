# Quick Start Guide - Mesh Shader Font Demo

## Build the Project

```powershell
cd C:\Users\romak\RiderProjects\Solution1
mkdir build
cd build
cmake ..
cmake --build . --config Release
```

## Get Required DLLs

Download DirectX Shader Compiler (DXC) from:
https://github.com/microsoft/DirectXShaderCompiler/releases

Extract and copy these files to `build\Release\`:
- `dxcompiler.dll`
- `dxil.dll`

## Run

```powershell
cd build\Release
.\MeshShaderFontDemo.exe
```

Press **ESC** to exit.

## Expected Result

You should see a window with "HELLO" rendered in white text on a dark blue background.
The text is generated entirely on the GPU using mesh shaders - no vertex buffers!

## Troubleshooting

### "Mesh Shaders are not supported"
Your GPU doesn't support DirectX 12 Ultimate mesh shaders.
Requires: NVIDIA RTX 20+, AMD RX 6000+, or Intel Arc.

### "dxcompiler.dll not found"
Copy the DLL files next to MeshShaderFontDemo.exe as described above.

### Black screen or crash
1. Update GPU drivers
2. Enable Windows Developer Mode
3. Check Windows SDK version (should be 10.0.19041.0+)

## Customize

Edit `shaders\MeshShader.hlsl` to:
- Change letter shapes
- Add new letters
- Modify colors
- Change layout

Then rebuild and run.

