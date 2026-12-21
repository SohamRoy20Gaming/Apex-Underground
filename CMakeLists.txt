cmake_minimum_required(VERSION 3.16)
project(ApexUnderground LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(ApexUnderground WIN32
    src/main.cpp
    assets/app.rc
)

target_include_directories(ApexUnderground PRIVATE src)

if(MSVC)
    target_compile_options(ApexUnderground PRIVATE /O2 /W3 /permissive- /DWIN32_LEAN_AND_MEAN /DNOMINMAX)
else()
    target_compile_options(ApexUnderground PRIVATE -O2 -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers -DWIN32_LEAN_AND_MEAN -DNOMINMAX)
    target_link_options(ApexUnderground PRIVATE -static-libgcc -static-libstdc++ -mwindows)
endif()

target_link_libraries(ApexUnderground PRIVATE opengl32 gdi32 user32 winmm)
