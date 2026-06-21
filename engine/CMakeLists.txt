# Licensed under the NextLevel Loco Custom Attribution License.
# Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
add_library(engine STATIC
    core/types.hpp
    core/integrity.hpp
    core/hash.hpp
    core/logger.hpp
    core/logger.cpp
    core/memory.hpp
    core/memory.cpp
    core/task_system.hpp
    core/task_system.cpp
    core/engine.hpp
    core/engine.cpp
    core/config.hpp
    core/config.cpp
    core/math.hpp
    ecs/ecs.hpp
    ecs/ecs.cpp
    render/renderer.hpp
    render/renderer.cpp
    render/sprite_batch.hpp
    render/sprite_batch.cpp
    physics/physics.hpp
    physics/physics.cpp
    physics/grid.hpp
    physics/grid.cpp
    physics/fluid.hpp
    physics/fluid.cpp
    input/input.hpp
    input/input.cpp
    audio/audio.hpp
    audio/audio.cpp
    resource/resource.hpp
    resource/resource.cpp
    resource/serializer.hpp
    resource/serializer.cpp
    render/debug_ui.hpp
    render/debug_ui.cpp
    render/particle.hpp
    render/particle.cpp
    render/fluid_renderer.hpp
    render/fluid_renderer.cpp
    net/network.hpp
    net/network.cpp
)

target_include_directories(engine PUBLIC
    $<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}>
    $<INSTALL_INTERFACE:include>
)

if(MSVC)
    target_compile_options(engine PRIVATE /W4 /O2 /GL /arch:SSE2)
    target_link_options(engine PRIVATE /LTCG)
else()
    target_compile_options(engine PRIVATE -Wall -Wextra -O2 -march=native -mtune=native)
endif()

target_link_libraries(engine PRIVATE d3d11 dxgi d3dcompiler XAudio2 ws2_32)

# ---------------------------------------------------------------------------
# Install rules — SDK distribution
#   cmake --install build --prefix ../../install
#   Output:
#     install/
#       include/engine/  (all headers, flat or tree)
#       lib/engine.lib   (static library)
#       cmake/           (CMake package config)
# ---------------------------------------------------------------------------

install(
    TARGETS engine
    EXPORT EngineTargets
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
    RUNTIME DESTINATION bin
)

install(
    DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/"
    DESTINATION include/engine
    FILES_MATCHING PATTERN "*.hpp"
    PATTERN "build" EXCLUDE
)

install(
    EXPORT EngineTargets
    FILE EngineTargets.cmake
    NAMESPACE Engine::
    DESTINATION cmake
)

# CMake config file for find_package(Engine)
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/EngineConfig.cmake"
    "include(\"\${CMAKE_CURRENT_LIST_DIR}/EngineTargets.cmake\")\n"
)
install(
    FILES "${CMAKE_CURRENT_BINARY_DIR}/EngineConfig.cmake"
    DESTINATION cmake
)
