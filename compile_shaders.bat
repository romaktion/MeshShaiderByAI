@echo off
echo ================================================
echo Pre-Compiling Shaders with DXC
echo ================================================
echo.

if not exist dxcompiler.dll (
    echo ERROR: dxcompiler.dll not found!
    echo Please place dxc.exe, dxcompiler.dll and dxil.dll in this directory
    pause
    exit /b 1
)

if not exist dxc.exe (
    echo ERROR: dxc.exe not found!
    echo Please copy dxc.exe from the DirectX Shader Compiler package
    pause
    exit /b 1
)

echo Compiling MeshShader.hlsl...
dxc.exe -T ms_6_5 -E main shaders\MeshShader.hlsl -Fo shaders\MeshShader.cso -Zi
if %ERRORLEVEL% NEQ 0 (
    echo.
    echo ERROR: Failed to compile MeshShader.hlsl
    pause
    exit /b 1
)
echo SUCCESS: MeshShader.cso created

echo.
echo Compiling PixelShader.hlsl...
dxc.exe -T ps_6_5 -E main shaders\PixelShader.hlsl -Fo shaders\PixelShader.cso -Zi
if %ERRORLEVEL% NEQ 0 (
    echo.
    echo ERROR: Failed to compile PixelShader.hlsl
    pause
    exit /b 1
)
echo SUCCESS: PixelShader.cso created

echo.
echo ================================================
echo All shaders compiled successfully!
echo ================================================
echo.
echo Compiled shader files:
dir shaders\*.cso
echo.
pause

