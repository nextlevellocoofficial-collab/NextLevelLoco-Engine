# Licensed under the NextLevel Loco Custom Attribution License.
# Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
cmake_minimum_required(VERSION 3.20)
project(Sandbox)

# Find the installed engine SDK
# After running `cmake --install build --prefix install`, the SDK layout is:
#   install/
#     include/engine/  (all .hpp files)
#     lib/engine.lib
#
# This project can be built standalone outside the engine tree.

# Option 1: Find via installed SDK
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../install")
    set(ENGINE_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../install")
    set(ENGINE_INCLUDE_DIR "${ENGINE_ROOT}/include")
    set(ENGINE_LIB_DIR "${ENGINE_ROOT}/lib")
else()
    # Option 2: In-tree development (engine/ is sibling)
    set(ENGINE_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/..")
    set(ENGINE_LIB_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../build/engine")
endif()

add_executable(sandbox WIN32 main.cpp)

target_include_directories(sandbox PRIVATE ${ENGINE_INCLUDE_DIR})
target_link_libraries(sandbox PRIVATE
    "${ENGINE_LIB_DIR}/engine.lib"
    d3d11.lib dxgi.lib d3dcompiler.lib XAudio2.lib ws2_32.lib
)

if(MSVC)
    target_compile_options(sandbox PRIVATE /W4 /O2 /arch:SSE2)
    target_link_options(sandbox PRIVATE /SUBSYSTEM:WINDOWS)
endif()
