# DXC Setup Guide

## What is DXC?

DXC (DirectX Shader Compiler) is Microsoft's compiler for HLSL shaders using Shader Model 6.0+, including mesh shaders.

## Required Files

You need **both** of these DLLs:
- `dxcompiler.dll` - The compiler itself
- `dxil.dll` - DXIL (DirectX Intermediate Language) signing library

Both files MUST be placed in the same directory as `MeshShaderFontDemo.exe`.

## Where to Get DXC

### Option 1: Official GitHub Releases (Recommended)

1. Go to: https://github.com/microsoft/DirectXShaderCompiler/releases
2. Find the latest release (e.g., v1.8.2403)
3. Download `dxc_2024_03_29.zip` (or similar, x64 version)
4. Extract the archive
5. Look in the `bin\x64\` folder
6. Copy both `dxcompiler.dll` and `dxil.dll`
7. Paste into `Solution1\build\Release\`

### Option 2: Windows SDK (If Available)

If you have Windows 10/11 SDK installed:
- Look in: `C:\Program Files (x86)\Windows Kits\10\bin\<version>\x64\`
- Copy both DLLs from there

## Installation Steps

```powershell
# 1. Navigate to your project
cd C:\Users\romak\RiderProjects\Solution1\build\Release

# 2. Verify these files exist:
dir
# Should show:
#   MeshShaderFontDemo.exe
#   shaders\
#   dxcompiler.dll  ← Must be here
#   dxil.dll        ← Must be here

# 3. Run the demo
.\MeshShaderFontDemo.exe
```

## Verification

Run this to check DLL presence:
```powershell
cd C:\Users\romak\RiderProjects\Solution1\build\Release
if (Test-Path dxcompiler.dll) { Write-Host "✓ dxcompiler.dll found" -ForegroundColor Green } else { Write-Host "✗ dxcompiler.dll MISSING" -ForegroundColor Red }
if (Test-Path dxil.dll) { Write-Host "✓ dxil.dll found" -ForegroundColor Green } else { Write-Host "✗ dxil.dll MISSING" -ForegroundColor Red }
```

## Common Issues

### Error: "dxcompiler.dll not found"
**Cause**: DLL not in the same folder as the .exe
**Fix**: Copy DLL to `build\Release\`

### Error: "Failed to get DxcCreateInstance"
**Cause**: Downloaded wrong architecture (x86 instead of x64)
**Fix**: Download the x64 version

### Error: "Failed to create DXC library instance"
**Cause**: `dxil.dll` is missing OR wrong version
**Fix**: 
- Ensure both DLLs are from the **same** DXC release
- Both must be x64 architecture
- Download latest release from GitHub

### Error: "The code execution cannot proceed because dxil.dll was not found"
**Cause**: `dxil.dll` is missing
**Fix**: Copy both `dxcompiler.dll` AND `dxil.dll`

## Which Version Should I Use?

**Recommendation**: Use the **latest stable release** from GitHub.

As of 2026, recommended versions:
- DXC v1.8.2403 or newer
- Look for releases from 2024 or later

Older versions may work but could have compatibility issues.

## Technical Note

The application loads DXC at runtime using `LoadLibraryW()` which searches:
1. Same directory as the .exe (recommended location)
2. System directories
3. Directories in PATH

For best results, always place DLLs next to your executable.

## Need Help?

If you still get errors after following this guide:
1. Verify you downloaded the **x64** version
2. Check that both DLLs are in the correct folder
3. Try the latest DXC release
4. Ensure your GPU supports DirectX 12 Ultimate
5. Update your GPU drivers

---

**Quick Summary:**
1. Download DXC from GitHub releases
2. Extract and find `bin\x64\dxcompiler.dll` and `bin\x64\dxil.dll`
3. Copy both to `build\Release\`
4. Run `MeshShaderFontDemo.exe`

