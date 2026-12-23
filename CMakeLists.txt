cmake_minimum_required(VERSION 3.10)
project(openfield)

set(CMAKE_CXX_STANDARD 26)

set(CMAKE_TOOLCHAIN_FILE "C:/Users/user/CLionProjects/openfield/vcpkg/scripts/buildsystems/vcpkg.cmake" CACHE STRING "")
set(VCPKG_TARGET_TRIPLET "x64-mingw-dynamic" CACHE STRING "")

set(CMAKE_PREFIX_PATH "${CMAKE_PREFIX_PATH};C:/Users/user/CLionProjects/openfield/vcpkg/installed/x64-mingw-dynamic")

cmake_policy(SET CMP0074 NEW)

set(ZLIB_ROOT "C:/Users/user/CLionProjects/openfield/vcpkg/installed/x64-mingw-dynamic")

find_package(OpenGL REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(GLEW CONFIG REQUIRED)
find_package(ZLIB REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(imgui CONFIG REQUIRED)
find_package(assimp CONFIG REQUIRED)
#find_package(stb CONFIG REQUIRED)

add_executable(openfield src/main.cpp
        src/graphics/tools/Shader.cpp
        src/graphics/tools/Shader.h
        src/utils/stbi.cpp
        src/graphics/Model/Mesh.h
        src/core/Camera.h
        src/graphics/Model/Model.h
        src/core/Window.h
        src/core/Window.cpp
        src/core/Input.cpp
        src/core/Input.h
        src/graphics/tools/Texture.cpp
        src/graphics/tools/Texture.h
        src/core/Globals.h
        src/core/Globals.cpp
        src/graphics/tools/LightManager.cpp
        src/graphics/tools/LightManager.h
        src/graphics/Renderer/Renderer.h
        src/graphics/Renderer/Renderer.cpp
        src/graphics/Heightmap/Heightmap.h
        src/graphics/PBR/PBRMaterial.cpp
        src/graphics/PBR/PBRMaterial.h
        src/graphics/PBR/IBLPrecompute.cpp
        src/graphics/PBR/IBLPrecompute.h
        src/graphics/Water/sourcefiles/WaterRenderer.cpp
        src/graphics/Water/headers/WaterRenderer.h
        src/graphics/Water/toolbox/RawModel.h
        src/graphics/Water/sourcefiles/WaterShader.cpp
        src/graphics/Water/headers/WaterShader.h
        src/graphics/Water/toolbox/Loader.h
        src/graphics/Water/toolbox/TextureData.h
        src/graphics/Water/toolbox/Loader.cpp
        src/graphics/Water/sourcefiles/WaterFrameBuffers.cpp
        src/graphics/Water/headers/WaterFrameBuffers.h
        src/graphics/Water/toolbox/GuiTexture.h
        src/graphics/Water/headers/Light.h
        src/graphics/Heightmap/Heightmap.cpp
        src/entities/Entity.cpp
        src/entities/Entity.h
        src/entities/Player.cpp
        src/entities/Player.h
)

target_link_libraries(openfield PRIVATE OpenGL::GL glfw GLEW::GLEW ZLIB::ZLIB glm::glm imgui::imgui assimp::assimp)
target_include_directories(openfield PRIVATE
        "C:/Users/user/CLionProjects/openfield/vcpkg/installed/x64-mingw-dynamic/include"
)