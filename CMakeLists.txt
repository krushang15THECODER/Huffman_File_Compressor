cmake_minimum_required(VERSION 3.16)
project(HuffmanCompressor VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BUILD_GUI "Build the Qt 6 Widgets desktop GUI" OFF)

# Existing CLI target (builds independently without Qt)
add_executable(huffman_cli
    src/main.cpp
)
target_include_directories(huffman_cli PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
set_target_properties(huffman_cli PROPERTIES
    OUTPUT_NAME "main"
)

# Optional Qt 6 Widgets GUI target
if(BUILD_GUI)
    find_package(Qt6 REQUIRED COMPONENTS Widgets)

    set(CMAKE_AUTOMOC ON)

    add_executable(HuffmanCompressorGUI WIN32
        gui/main_gui.cpp
        gui/MainWindow.h
        gui/MainWindow.cpp
        gui/CompressionWorker.h
        gui/CompressionWorker.cpp
    )

    target_include_directories(HuffmanCompressorGUI PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${CMAKE_CURRENT_SOURCE_DIR}/gui
    )

    target_link_libraries(HuffmanCompressorGUI PRIVATE
        Qt6::Widgets
    )
endif()
