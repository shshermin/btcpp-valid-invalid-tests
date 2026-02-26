cmake_minimum_required(VERSION 3.16)
project(bt_error_check VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ── BehaviorTree.CPP ─────────────────────────────────────────────────────
find_package(behaviortree_cpp REQUIRED)

# ── Single executable ────────────────────────────────────────────────────
add_executable(${PROJECT_NAME} src/main.cpp)
target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(${PROJECT_NAME} PRIVATE BT::behaviortree_cpp)

# ── Copy DLLs on Windows (vcpkg) ────────────────────────────────────────
if(WIN32)
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_RUNTIME_DLLS:${PROJECT_NAME}>
        $<TARGET_FILE_DIR:${PROJECT_NAME}>
        COMMAND_EXPAND_LISTS
    )
endif()

# ── Convenience targets ─────────────────────────────────────────────────
add_custom_target(run_valid
    COMMAND $<TARGET_FILE:${PROJECT_NAME}> ${CMAKE_SOURCE_DIR}/APTree.xml
    WORKING_DIRECTORY $<TARGET_FILE_DIR:${PROJECT_NAME}>
    DEPENDS ${PROJECT_NAME}
)

add_custom_target(run_invalid
    COMMAND $<TARGET_FILE:${PROJECT_NAME}> ${CMAKE_SOURCE_DIR}/APTreeInvalid.xml
    WORKING_DIRECTORY $<TARGET_FILE_DIR:${PROJECT_NAME}>
    DEPENDS ${PROJECT_NAME}
)