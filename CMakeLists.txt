cmake_minimum_required(VERSION 3.20)
project(ATCommandTest VERSION 2.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(AT_BUILD_GUI "Build Dear ImGui + SDL2 + OpenGL3 desktop GUI" ON)
option(AT_BUILD_TESTS "Build GoogleTest unit test suite" ON)

if(WIN32 AND MINGW AND NOT DEFINED CMAKE_PREFIX_PATH)
    set(_octave_mingw "C:/Program Files/GNU Octave/Octave-11.3.0/mingw64")
    if(EXISTS "${_octave_mingw}/lib/cmake/SDL2")
        list(APPEND CMAKE_PREFIX_PATH "${_octave_mingw}")
    endif()
endif()

function(at_enable_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wno-missing-field-initializers)
    endif()
endfunction()

function(at_configure_release_size target)
    if(MSVC)
        target_compile_options(${target} PRIVATE
            $<$<OR:$<CONFIG:Release>,$<CONFIG:MinSizeRel>>:/O1 /Gy /Gw>
        )
    elseif(NOT MINGW)
        target_compile_options(${target} PRIVATE
            $<$<OR:$<CONFIG:Release>,$<CONFIG:MinSizeRel>>:-Os -ffunction-sections -fdata-sections>
        )
    endif()
endfunction()

function(at_configure_release_link target)
    if(MSVC)
        target_link_options(${target} PRIVATE
            $<$<OR:$<CONFIG:Release>,$<CONFIG:MinSizeRel>>:/OPT:REF /OPT:ICF /DEBUG:NONE>
        )
    elseif(MINGW)
        target_link_options(${target} PRIVATE
            $<$<OR:$<CONFIG:Release>,$<CONFIG:MinSizeRel>>:-Wl,-s>
        )
    else()
        target_link_options(${target} PRIVATE
            $<$<OR:$<CONFIG:Release>,$<CONFIG:MinSizeRel>>:-Wl,--gc-sections -Wl,-s>
        )
    endif()
endfunction()

# ---------------------------------------------------------------------------
# Fetch boost-ext/sml (single-header C++ FSM, zero Boost dependencies)
# ---------------------------------------------------------------------------
include(FetchContent)
FetchContent_Declare(
    boost_sml
    GIT_REPOSITORY https://github.com/boost-ext/sml.git
    GIT_TAG v1.1.11
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(boost_sml)

# ---------------------------------------------------------------------------
# atcore: Pure C++20 library (zero OS / UI dependencies)
# ---------------------------------------------------------------------------
add_library(atcore STATIC
    src/core/RxFramer.cpp
    src/core/Parsers.cpp
    src/core/MqttPacketEncoder.cpp
    src/core/XmlConfig.cpp
    src/core/AtCommandCatalog.cpp
    src/core/AtEngine.cpp
    src/core/Workflows.cpp
    src/core/ScriptRunner.cpp
)
target_include_directories(atcore
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_include_directories(atcore
    SYSTEM PRIVATE ${boost_sml_SOURCE_DIR}/include
)
at_enable_warnings(atcore)
at_configure_release_size(atcore)

# ---------------------------------------------------------------------------
# atplatform: Windows & Linux OS HAL
# ---------------------------------------------------------------------------
find_package(Threads REQUIRED)

set(ATPLATFORM_SOURCES
    src/platform/SystemAdapters.cpp
)
if(WIN32)
    list(APPEND ATPLATFORM_SOURCES src/platform/Win32Serial.cpp)
else()
    list(APPEND ATPLATFORM_SOURCES src/platform/PosixSerial.cpp)
endif()

add_library(atplatform STATIC ${ATPLATFORM_SOURCES})
target_include_directories(atplatform PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(atplatform PUBLIC atcore Threads::Threads)
if(WIN32)
    target_link_libraries(atplatform PRIVATE setupapi)
endif()
at_enable_warnings(atplatform)
at_configure_release_size(atplatform)

# ---------------------------------------------------------------------------
# Unit tests (GoogleTest)
# ---------------------------------------------------------------------------
if(AT_BUILD_TESTS)
    include(FetchContent)
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.15.2
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(googletest)

    enable_testing()
    include(GoogleTest)

    add_executable(atcore_tests
        tests/test_rx_framer.cpp
        tests/test_parsers.cpp
        tests/test_mqtt_packets.cpp
        tests/test_config.cpp
        tests/test_at_engine.cpp
        tests/test_workflows.cpp
        tests/test_script_runner.cpp
    )
    target_include_directories(atcore_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests)
    target_compile_definitions(atcore_tests PRIVATE AT_SCRIPTS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/scripts")
    target_link_libraries(atcore_tests PRIVATE atcore GTest::gtest_main Threads::Threads)
    at_enable_warnings(atcore_tests)

    gtest_discover_tests(atcore_tests)

    if(WIN32 AND MINGW)
        get_filename_component(_mingw_bin_dir "${CMAKE_CXX_COMPILER}" DIRECTORY)
        foreach(_dll libstdc++-6.dll libgcc_s_seh-1.dll libwinpthread-1.dll)
            if(EXISTS "${_mingw_bin_dir}/${_dll}")
                add_custom_command(TARGET atcore_tests POST_BUILD
                    COMMAND ${CMAKE_COMMAND} -E copy_if_different
                        "${_mingw_bin_dir}/${_dll}"
                        "$<TARGET_FILE_DIR:atcore_tests>/${_dll}"
                    COMMENT "Copying ${_dll} to atcore_tests output directory"
                )
            endif()
        endforeach()
    endif()
endif()

# ---------------------------------------------------------------------------
# Desktop GUI (Dear ImGui + SDL2 + OpenGL3) & CLI Script Runner
# ---------------------------------------------------------------------------
if(AT_BUILD_GUI)
    include(FetchContent)
    find_package(SDL2 REQUIRED)
    find_package(OpenGL REQUIRED)

    FetchContent_Declare(
        imgui
        GIT_REPOSITORY https://github.com/ocornut/imgui.git
        GIT_TAG v1.91.8
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(imgui)

    add_library(imgui_sdl2_gl3 STATIC
        ${imgui_SOURCE_DIR}/imgui.cpp
        ${imgui_SOURCE_DIR}/imgui_draw.cpp
        ${imgui_SOURCE_DIR}/imgui_tables.cpp
        ${imgui_SOURCE_DIR}/imgui_widgets.cpp
        ${imgui_SOURCE_DIR}/backends/imgui_impl_sdl2.cpp
        ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
        ${imgui_SOURCE_DIR}/misc/cpp/imgui_stdlib.cpp
    )
    target_include_directories(imgui_sdl2_gl3 PUBLIC
        ${imgui_SOURCE_DIR}
        ${imgui_SOURCE_DIR}/backends
        ${imgui_SOURCE_DIR}/misc/cpp
    )
    target_compile_definitions(imgui_sdl2_gl3 PUBLIC SDL_MAIN_HANDLED)
    if(TARGET SDL2::SDL2)
        target_link_libraries(imgui_sdl2_gl3 PUBLIC SDL2::SDL2 OpenGL::GL)
    else()
        target_include_directories(imgui_sdl2_gl3 PUBLIC ${SDL2_INCLUDE_DIRS})
        target_link_libraries(imgui_sdl2_gl3 PUBLIC ${SDL2_LIBRARIES} OpenGL::GL)
    endif()
    at_configure_release_size(imgui_sdl2_gl3)

    set(APP_ICON_OBJ "")
    if(WIN32)
        if(MINGW)
            set(_rc_compiler "${CMAKE_RC_COMPILER}")
            if(NOT _rc_compiler)
                find_program(_rc_compiler windres)
            endif()
            if(_rc_compiler)
                set(APP_ICON_OBJ "${CMAKE_CURRENT_BINARY_DIR}/app_icon.obj")
                add_custom_command(
                    OUTPUT "${APP_ICON_OBJ}"
                    COMMAND "${_rc_compiler}" -O coff
                        -i "${CMAKE_CURRENT_SOURCE_DIR}/assets/app_icon.rc"
                        -o "${APP_ICON_OBJ}"
                    DEPENDS
                        "${CMAKE_CURRENT_SOURCE_DIR}/assets/app_icon.rc"
                        "${CMAKE_CURRENT_SOURCE_DIR}/assets/LOGO_TD.ico"
                    COMMENT "Compiling Windows app icon resource"
                    VERBATIM
                )
            endif()
        else()
            set(APP_ICON_OBJ "${CMAKE_CURRENT_SOURCE_DIR}/assets/app_icon.rc")
        endif()
    endif()

    add_executable(at_command_test
        src/main.cpp
        src/ui/MainApp.cpp
        ${APP_ICON_OBJ}
    )
    set_target_properties(at_command_test PROPERTIES OUTPUT_NAME "AT_Command_Test")
    target_include_directories(at_command_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_compile_definitions(at_command_test PRIVATE SDL_MAIN_HANDLED)
    target_link_libraries(at_command_test PRIVATE
        atcore
        atplatform
        imgui_sdl2_gl3
    )
    at_enable_warnings(at_command_test)
    at_configure_release_size(at_command_test)
    at_configure_release_link(at_command_test)

    add_custom_command(TARGET at_command_test POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/scripts"
            "$<TARGET_FILE_DIR:at_command_test>/scripts"
        COMMENT "Copying bundled AT test scripts to output directory"
    )

    if(WIN32 AND MINGW)
        get_filename_component(_mingw_bin_dir "${CMAKE_CXX_COMPILER}" DIRECTORY)
        foreach(_dll SDL2.dll libstdc++-6.dll libgcc_s_seh-1.dll libwinpthread-1.dll)
            if(EXISTS "${_mingw_bin_dir}/${_dll}")
                add_custom_command(TARGET at_command_test POST_BUILD
                    COMMAND ${CMAKE_COMMAND} -E copy_if_different
                        "${_mingw_bin_dir}/${_dll}"
                        "$<TARGET_FILE_DIR:at_command_test>/${_dll}"
                    COMMENT "Copying ${_dll} to at_command_test output directory"
                )
            endif()
        endforeach()
    endif()
endif()
