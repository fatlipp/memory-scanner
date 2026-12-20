cmake_minimum_required(VERSION 3.20)
project(MemoryScanner LANGUAGES CXX)

add_executable(memory_scanner src/main.cpp)
target_link_libraries(memory_scanner PRIVATE user32)
target_compile_features(memory_scanner PRIVATE cxx_std_17)
target_include_directories(memory_scanner PRIVATE src)

if(MSVC)
    target_compile_options(memory_scanner PRIVATE /W4 /permissive-)
    set_property(TARGET memory_scanner PROPERTY
        MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"
    )
endif()