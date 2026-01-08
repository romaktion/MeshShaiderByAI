cmake_minimum_required(VERSION 3.20)
project(MeshShaderFontDemo LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Source files
set(SOURCES
    src/main.cpp
    src/D3D12Context.cpp
    src/D3D12Context.h
    src/FontParser.cpp
    src/FontParser.h
    src/GlyphData.cpp
    src/GlyphData.h
)

# Shader files
set(SHADERS
    shaders/MeshShader.hlsl
    shaders/PixelShader.hlsl
)

# Create executable (temporarily console for debugging)
add_executable(${PROJECT_NAME} ${SOURCES})

# Link libraries
target_link_libraries(${PROJECT_NAME} PRIVATE
    d3d12.lib
    dxgi.lib
    dxguid.lib
    d3dcompiler.lib
)

# Copy shaders to output directory
foreach(SHADER ${SHADERS})
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_SOURCE_DIR}/${SHADER}
        $<TARGET_FILE_DIR:${PROJECT_NAME}>/${SHADER}
    )
endforeach()

# Set startup project
set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT ${PROJECT_NAME})

