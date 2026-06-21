# Licensed under the NextLevel Loco Custom Attribution License.
# Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
add_executable(demo main.cpp)
target_link_libraries(demo PRIVATE engine)
target_include_directories(demo PRIVATE ${CMAKE_SOURCE_DIR})
