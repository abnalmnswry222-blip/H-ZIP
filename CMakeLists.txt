cmake_minimum_required(VERSION 3.22)
project(HZIP VERSION 1.0.0 LANGUAGES CXX RC)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/utf-8 /W4)
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
endif()

include(FetchContent)

# Configure bit7z for Windows native wide strings, auto format detection, and 7-Zip-zstd compatibility
set(BIT7Z_AUTO_FORMAT ON CACHE BOOL "" FORCE)
set(BIT7Z_DETECT_FROM_EXTENSION ON CACHE BOOL "" FORCE)
set(BIT7Z_USE_NATIVE_STRING ON CACHE BOOL "" FORCE)
set(BIT7Z_DISABLE_ZIP_ASCII_PWD_CHECK ON CACHE BOOL "" FORCE)
set(BIT7Z_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(BIT7Z_BUILD_DOCS OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    bit7z
    GIT_REPOSITORY https://github.com/rikyoz/bit7z.git
    GIT_TAG        v4.1.0
)
FetchContent_MakeAvailable(bit7z)

# Shared core + shell + cli library
add_library(hzip_core STATIC
    src/core/AppSettings.cpp
    src/core/ArchiveEngine.cpp
    src/cli/CliRunner.cpp
    src/shell/ShellIntegration.cpp
    src/shell/OleDragDrop.cpp
)
target_include_directories(hzip_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(hzip_core PUBLIC
    bit7z
    ole32
    shell32
    shlwapi
    advapi32
)

# Main Desktop GUI + CLI Executable
add_executable(H-ZIP WIN32
    src/main.cpp
    src/ui/DarkTheme.cpp
    src/ui/Dialogs.cpp
    src/ui/MainWindow.cpp
    resources/hzip.rc
)
target_link_libraries(H-ZIP PRIVATE
    hzip_core
    comctl32
    comdlg32
    d2d1
    dwrite
    dwmapi
    uxtheme
)
set_target_properties(H-ZIP PROPERTIES
    OUTPUT_NAME "H-ZIP"
)
if(MSVC)
    target_link_options(H-ZIP PRIVATE /MANIFEST:NO)
endif()

# Automated CTest suite
enable_testing()
add_executable(hzip_tests tests/test_engine.cpp)
target_link_libraries(hzip_tests PRIVATE hzip_core)
add_test(NAME HZipCoreEngineTests COMMAND hzip_tests)
