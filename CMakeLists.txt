cmake_minimum_required(VERSION 3.20)

# 1. Locate vcpkg toolchain (respects -DCMAKE_TOOLCHAIN_FILE, $ENV{VCPKG_ROOT}, or C:/dev/vcpkg)
set(VCPKG_MANIFEST_MODE OFF CACHE BOOL "Use classic vcpkg installed packages by default")
if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    if(DEFINED ENV{VCPKG_ROOT} AND EXISTS "$ENV{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake")
        set(CMAKE_TOOLCHAIN_FILE "$ENV{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake" CACHE STRING "Vcpkg toolchain file")
    elseif(EXISTS "C:/dev/vcpkg/scripts/buildsystems/vcpkg.cmake")
        set(CMAKE_TOOLCHAIN_FILE "C:/dev/vcpkg/scripts/buildsystems/vcpkg.cmake" CACHE STRING "Vcpkg toolchain file")
    endif()
endif()

project(OpenGLApp VERSION 1.0 LANGUAGES CXX C)

# 2. Use C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 3. Find packages installed by vcpkg
find_package(OpenGL REQUIRED)
find_package(FreeGLUT CONFIG REQUIRED)

# 4. Add your source files (add more .cpp files here as your project grows)
add_executable(OpenGLApp
    src/main.cpp
    src/components/camera.cpp
    src/components/environment.cpp
    src/components/flag.cpp
    src/components/geometry.cpp
    src/components/ground.cpp
    src/components/lawns.cpp
    src/components/monument.cpp
    src/components/platform.cpp
    src/components/player.cpp
    src/components/pool.cpp
    src/components/sky.cpp
    src/components/textures.cpp
)

# 5. Link the libraries to your executable
target_link_libraries(OpenGLApp PRIVATE
    OpenGL::GL
    OpenGL::GLU
    FreeGLUT::freeglut
)