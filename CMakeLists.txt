cmake_minimum_required(VERSION 3.20)
project(ktsndopt LANGUAGES C CXX RC)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(KRKRZ_VARIANT WIN CACHE STRING "Kirikiri Z build variant")
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

if(NOT WIN32 OR NOT KRKRZ_VARIANT STREQUAL "WIN" OR TVP_STATIC_PLUGIN)
    message(FATAL_ERROR "Build ktsndopt as a dynamic plugin for x86-windows-win or x64-windows-win")
endif()

if(NOT TPSTUB_DIR)
    # Match the engine's submodule when building the plugin on its own.
    include(FetchContent)
    FetchContent_Declare(krkrz_stub
        GIT_REPOSITORY https://github.com/wamsoft/tp_stub.git
        GIT_TAG 35ef31ad063023198346d8c57f2c411d8d597a9d)
    FetchContent_MakeAvailable(krkrz_stub)
    set(TPSTUB_DIR "${krkrz_stub_SOURCE_DIR}")
endif()
# Preserve the selected SDK when krkrz.cmake initializes its cache defaults.
set(TPSTUB_DIR "${TPSTUB_DIR}" CACHE PATH "Kirikiri Z plugin stub")
include("${TPSTUB_DIR}/krkrz.cmake")

set(banners
    src/art/IDB_BANNER_BGM.bmp
    src/art/IDB_BANNER_SE.bmp
    src/art/IDB_BANNER_ENV.bmp
    src/art/IDB_BANNER_VOICE.bmp
    src/art/IDB_BANNER_BGV.bmp)
list(TRANSFORM banners PREPEND "${CMAKE_CURRENT_SOURCE_DIR}/")
set_property(SOURCE src/dialog.rc APPEND PROPERTY OBJECT_DEPENDS "${banners}")

krkrz_plugin(ktsndopt
    SOURCES src/plugin.cpp src/dialog.cpp src/settings.h src/resource.h
            src/dialog.rc src/ktsndopt.def
    INCLUDES "${CMAKE_CURRENT_SOURCE_DIR}/src"
    LIBRARIES comctl32 user32 gdi32
    DEFINITIONS UNICODE _UNICODE)
target_compile_features(ktsndopt PRIVATE cxx_std_17)
set_target_properties(ktsndopt PROPERTIES PREFIX "")

# The engine collects and installs registered plugin targets itself.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    if(CMAKE_SIZEOF_VOID_P EQUAL 8)
        set(plugin_dir plugin64)
    else()
        set(plugin_dir plugin)
    endif()
    install(TARGETS ktsndopt RUNTIME DESTINATION ${plugin_dir})
    install(FILES licenses/ktsndopt-banners.txt licenses/Kirikiri-Z.txt DESTINATION licenses/plugins)
    install(DIRECTORY tests/dialog DESTINATION tests)
    install(FILES README.md DESTINATION .)

    option(BUILD_TESTING "Build plugin checks" OFF)
    if(BUILD_TESTING)
        enable_testing()
        add_executable(check_settings tests/settings.cpp)
        target_compile_features(check_settings PRIVATE cxx_std_17)
        add_test(NAME settings COMMAND check_settings)
        add_executable(check_plugin tests/check_plugin.cpp)
        target_compile_features(check_plugin PRIVATE cxx_std_17)
        add_dependencies(check_plugin ktsndopt)
        add_test(NAME load_plugin COMMAND check_plugin "$<TARGET_FILE:ktsndopt>")

        add_executable(check_dialog tests/check_dialog.cpp src/dialog.cpp src/dialog.rc)
        target_compile_features(check_dialog PRIVATE cxx_std_17)
        target_include_directories(check_dialog PRIVATE src)
        target_compile_definitions(check_dialog PRIVATE UNICODE _UNICODE)
        target_link_libraries(check_dialog PRIVATE comctl32 user32 gdi32)
        add_test(NAME dialog COMMAND check_dialog)
        set_tests_properties(dialog PROPERTIES TIMEOUT 15)
    endif()
endif()
