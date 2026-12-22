cmake_minimum_required(VERSION 3.16)
project(NexusArcade LANGUAGES CXX)

find_package(SFML 2.6 COMPONENTS graphics window audio system CONFIG REQUIRED)
add_executable(NexusArcade src/main.cpp)
target_compile_features(NexusArcade PRIVATE cxx_std_17)
target_link_libraries(NexusArcade PRIVATE sfml-graphics sfml-window sfml-audio sfml-system)

add_custom_command(TARGET NexusArcade POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:NexusArcade>/assets"
    VERBATIM)
