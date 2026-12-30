cmake_minimum_required(VERSION 3.20)
project(beatmatrix C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(BMX_BUILD_TESTS "Build unit tests" ON)
option(BMX_BUILD_TOOLS "Build offline verification & acoustic calibration tool" ON)
option(BMX_ENABLE_SANITIZERS "Enable ASan + UBSan (Linux GCC/Clang)" OFF)
option(BMX_BUILD_WEB "Build Emscripten WebAssembly module" OFF)

if (CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Werror)
    if (BMX_ENABLE_SANITIZERS)
        add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
        add_link_options(-fsanitize=address,undefined)
    endif()
endif()

set(BMX_CORE_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/core/bmx_voice.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/core/bmx_gen.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/core/bmx_chop.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/core/bmx_fx.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/core/bmx_storage.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/core/bmx_gfx.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/core/bmx_ui.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/core/bmx_engine.c"
)

add_library(bmx_core STATIC ${BMX_CORE_SOURCES})
target_include_directories(bmx_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/core/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/hal"
)
if (UNIX AND NOT EMSCRIPTEN)
    target_link_libraries(bmx_core PUBLIC m)
endif()

if (NOT EMSCRIPTEN AND NOT BMX_BUILD_WEB)
    add_library(bmx_hal_test STATIC
        "${CMAKE_CURRENT_SOURCE_DIR}/platform/test/bmx_hal_test.c"
    )
    target_include_directories(bmx_hal_test PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/hal"
        "${CMAKE_CURRENT_SOURCE_DIR}/core/include"
    )

    if (BMX_BUILD_TESTS)
        enable_testing()
        function(bmx_add_test name src)
            add_executable(${name} "${CMAKE_CURRENT_SOURCE_DIR}/${src}")
            target_link_libraries(${name} PRIVATE bmx_core bmx_hal_test)
            if (UNIX AND NOT APPLE)
                target_link_libraries(${name} PRIVATE m)
            endif()
            add_test(NAME ${name} COMMAND ${name})
        endfunction()

        bmx_add_test(test_bmx_dsp_synth  tests/unit/test_bmx_dsp_synth.c)
        bmx_add_test(test_bmx_seq_stack  tests/unit/test_bmx_seq_stack.c)
        bmx_add_test(test_bmx_perf_audio tests/unit/test_bmx_perf_audio.c)
    endif()

    if (BMX_BUILD_TOOLS)
        add_executable(bmx_verify "${CMAKE_CURRENT_SOURCE_DIR}/tools/bmx_verify.c")
        target_link_libraries(bmx_verify PRIVATE bmx_core bmx_hal_test)
        if (UNIX AND NOT APPLE)
            target_link_libraries(bmx_verify PRIVATE m)
        endif()
        set_target_properties(bmx_verify PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/tools")
    endif()
endif()

if (EMSCRIPTEN OR BMX_BUILD_WEB)
    add_executable(beatmatrix_web "${CMAKE_CURRENT_SOURCE_DIR}/platform/web/main_web.c")
    target_include_directories(beatmatrix_web PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/hal")
    target_link_libraries(beatmatrix_web PRIVATE bmx_core)
    set_target_properties(beatmatrix_web PROPERTIES OUTPUT_NAME "beatmatrix" SUFFIX ".js")
    target_link_options(beatmatrix_web PRIVATE
        "-sMODULARIZE=1"
        "-sEXPORT_NAME=BeatMatrixModule"
        "-sALLOW_MEMORY_GROWTH=1"
        "-sEXPORTED_FUNCTIONS=['_malloc','_free','_bmx_web_init','_bmx_web_process','_bmx_web_service','_bmx_web_render','_bmx_web_fb_rgba','_bmx_web_button','_bmx_web_key','_bmx_web_encoder','_bmx_web_btn_led','_bmx_web_key_led']"
        "-sEXPORTED_RUNTIME_METHODS=['HEAPF32','HEAPU8']"
    )
endif()
