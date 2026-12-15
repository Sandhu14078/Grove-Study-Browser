# Build with CMake and SFML 2.x. See the README for instructions.
cmake_minimum_required(VERSION 3.16)
project(Grove LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SFML 2.5 CONFIG REQUIRED COMPONENTS graphics window system)
add_executable(search_dsa src/main.cpp modules/ui/AppGUI.cpp modules/engine/Item.cpp modules/engine/SearchEngine.cpp modules/engine/Maps.cpp)
target_link_libraries(search_dsa PRIVATE sfml-graphics sfml-window sfml-system)

# Keep the working directory self-contained when launching from the build folder.
add_custom_command(TARGET search_dsa POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/data" "$<TARGET_FILE_DIR:search_dsa>/data"
    VERBATIM)

if(WIN32 AND NOT SFML_STATIC_LIBRARIES)
    foreach(module sfml-graphics sfml-window sfml-system)
        add_custom_command(TARGET search_dsa POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "$<TARGET_FILE:${module}>" "$<TARGET_FILE_DIR:search_dsa>"
            VERBATIM)
    endforeach()
endif()
