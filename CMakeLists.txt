cmake_minimum_required(VERSION 3.20)
project(csgo_x86_reversed LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(AW_PARTIAL_CRT
  "Use standard MSVC CRT initialization from the reconstructed DLL entry point"
  ON)

if(MSVC)
  # The original image links only the exports listed in src/imports-x86 and
  # owns its CRT startup, allocators, and initializer table.
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded")
  # set(CMAKE_C_FLAGS_DEBUG "/Od /Ob0 /Zi /RTC- /GS-")
  # set(CMAKE_CXX_FLAGS_DEBUG "/Od /Ob0 /Zi /RTC- /GS-")
  set(CMAKE_C_FLAGS_DEBUG "/Od /Ob0 /Zi")
  set(CMAKE_CXX_FLAGS_DEBUG "/Od /Ob0 /Zi")
  # add_compile_options("/wd4075" "/RTC-" "/DNDEBUG" "/U_DEBUG" "/fp:fast")
  add_compile_options("/wd4075" "/DNDEBUG" "/U_DEBUG" "/fp:fast")
  add_compile_options("$<$<COMPILE_LANGUAGE:CXX>:/EHs-c->")
  add_compile_definitions("WIN32_LEAN_AND_MEAN" "NOMINMAX"
    "_HAS_EXCEPTIONS=0" "_ITERATOR_DEBUG_LEVEL=0"
    "_NO_CRT_STDIO_INLINE" "_USE_STD_VECTOR_ALGORITHMS=0")
  # Route C++ initializers from every project library to the deferred table.
  add_compile_options("$<$<COMPILE_LANGUAGE:CXX>:/FI${CMAKE_CURRENT_SOURCE_DIR}/src/aw-crt-x86/init_seg.hpp>")
endif()

if(MSVC AND WIN32 AND CMAKE_SIZEOF_VOID_P EQUAL 4)
  set(AW_X86_IMPORT_LIBS)
  foreach(import_module kernel32 user32 gdi32 shell32 ntdll msvcrt)
    set(import_def "${CMAKE_CURRENT_SOURCE_DIR}/src/imports-x86/${import_module}.def")
    set(import_lib "${CMAKE_CURRENT_BINARY_DIR}/aw_${import_module}_x86.lib")
    add_custom_command(
      OUTPUT "${import_lib}"
      COMMAND "${CMAKE_AR}" /nologo /machine:x86
              "/def:${import_def}" "/out:${import_lib}"
      DEPENDS "${import_def}"
      VERBATIM
    )
    list(APPEND AW_X86_IMPORT_LIBS "${import_lib}")
  endforeach()
  add_custom_target(aw_x86_import_libs DEPENDS ${AW_X86_IMPORT_LIBS})
endif()

# Original library decomposition observed in csgo-x86.map (32-bit x86 MSVC):
# Third-party dependencies:
#   - luajit-x86 (62 C translation units and one generated x86 VM object)
#   - fmt-x86 (fmtlib v9)

# Target: aw_crt_x86
file(GLOB_RECURSE AW_CRT_X86_SRCS "src/aw-crt-x86/*.cpp")
# These files describe the original freestanding CRT. The rebuilt DLL uses
# the platform CRT for runtime services and a private initializer table.
list(REMOVE_ITEM AW_CRT_X86_SRCS
  "${CMAKE_CURRENT_SOURCE_DIR}/src/aw-crt-x86/freestanding/atexit.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/aw-crt-x86/freestanding/initializer_bounds.cpp")
if(MSVC)
  # The no-exceptions MSVC standard headers provide these stdext definitions
  # inline in every translation unit.
  list(REMOVE_ITEM AW_CRT_X86_SRCS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/aw-crt-x86/stdext_exception.cpp")
  if(AW_PARTIAL_CRT)
    list(REMOVE_ITEM AW_CRT_X86_SRCS
      "${CMAKE_CURRENT_SOURCE_DIR}/src/aw-crt-x86/file.cpp"
      "${CMAKE_CURRENT_SOURCE_DIR}/src/aw-crt-x86/float.cpp"
      "${CMAKE_CURRENT_SOURCE_DIR}/src/aw-crt-x86/new.cpp"
      "${CMAKE_CURRENT_SOURCE_DIR}/src/aw-crt-x86/std.cpp"
      "${CMAKE_CURRENT_SOURCE_DIR}/src/aw-crt-x86/string.cpp")
  endif()
endif()
if(AW_CRT_X86_SRCS)
  add_library(aw_crt_x86 STATIC ${AW_CRT_X86_SRCS})
  if(MSVC AND AW_PARTIAL_CRT)
    target_compile_definitions(aw_crt_x86 PUBLIC AW_PARTIAL_CRT=1)
  endif()
  if(WIN32)
    target_link_libraries(aw_crt_x86 PRIVATE ntdll)
  endif()
  if(WIN32 AND CMAKE_SIZEOF_VOID_P EQUAL 4)
    if(MSVC AND NOT AW_PARTIAL_CRT)
      enable_language(ASM_MASM)
      target_sources(aw_crt_x86 PRIVATE src/aw-crt-x86/runtime_x86.asm)
    elseif(MINGW)
      enable_language(ASM)
      target_sources(aw_crt_x86 PRIVATE src/aw-crt-x86/runtime_x86.S)
    endif()
  endif()
  if(MINGW AND CMAKE_SIZEOF_VOID_P EQUAL 4 AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    set_source_files_properties(src/aw-crt-x86/float.cpp PROPERTIES COMPILE_OPTIONS "-msse2;-mfpmath=sse")
  endif()
  if(MSVC AND NOT AW_PARTIAL_CRT)
    set_source_files_properties(src/aw-crt-x86/float.cpp PROPERTIES COMPILE_OPTIONS "/Oi-")
  endif()
  target_include_directories(aw_crt_x86 PUBLIC src include)
endif()

# Target: aw_core_x86
file(GLOB_RECURSE AW_CORE_X86_SRCS "src/aw-core-x86/*.cpp")
if(AW_CORE_X86_SRCS)
  add_library(aw_core_x86 STATIC ${AW_CORE_X86_SRCS})
  if(MINGW AND CMAKE_SIZEOF_VOID_P EQUAL 4 AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    # Scalar arithmetic in these routines rounds to single precision in SSE.
    set_source_files_properties(
      src/aw-core-x86/angletype.cpp src/aw-core-x86/eulerangles.cpp src/aw-core-x86/matrix2x3.cpp
      src/aw-core-x86/matrix3x4.cpp src/aw-core-x86/matrix4.cpp src/aw-core-x86/quaternion.cpp
      src/aw-core-x86/round.cpp src/aw-core-x86/simplerandom.cpp src/aw-core-x86/vector2.cpp src/aw-core-x86/vector3.cpp
      PROPERTIES COMPILE_OPTIONS "-msse2;-mfpmath=sse")
  endif()
  target_link_libraries(aw_core_x86 PRIVATE aw_crt_x86 fmt_x86)
  target_link_libraries(aw_crt_x86 PRIVATE aw_core_x86)
  target_include_directories(aw_core_x86 PUBLIC src include)
endif()

# Target: aw_net_x86
file(GLOB_RECURSE AW_NET_X86_SRCS "src/aw-net-x86/*.cpp")
if(AW_NET_X86_SRCS)
  add_library(aw_net_x86 STATIC ${AW_NET_X86_SRCS})
  target_include_directories(aw_net_x86 PUBLIC src include)
endif()

# Target: aw_gfx_x86
file(GLOB_RECURSE AW_GFX_X86_SRCS "src/aw-gfx-x86/*.cpp")
if(AW_GFX_X86_SRCS)
  add_library(aw_gfx_x86 STATIC ${AW_GFX_X86_SRCS})
  if(MINGW AND CMAKE_SIZEOF_VOID_P EQUAL 4 AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    set_source_files_properties(src/aw-gfx-x86/canvas_rect.cpp src/aw-gfx-x86/canvas_roundrect.cpp src/aw-gfx-x86/vertexutils.cpp
                                src/aw-gfx-x86/pngloader.cpp src/aw-gfx-x86/svgloader.cpp
                                PROPERTIES COMPILE_OPTIONS "-msse2;-mfpmath=sse")
  endif()
  target_include_directories(aw_gfx_x86 PUBLIC src include)
  target_link_libraries(aw_gfx_x86 PRIVATE fmt_x86)
endif()

# Target: aw_hk_x86
file(GLOB_RECURSE AW_HK_X86_SRCS "src/aw-hk-x86/*.cpp")
if(AW_HK_X86_SRCS)
  add_library(aw_hk_x86 STATIC ${AW_HK_X86_SRCS})
  target_include_directories(aw_hk_x86 PUBLIC src include)
  target_link_libraries(aw_hk_x86 PUBLIC fmt_x86)
endif()

# Target: aw_ui_x86
add_library(fmt_x86 STATIC third_party/fmt/src/format.cc src/fmt-x86/format_error.cpp)
target_compile_definitions(fmt_x86 PRIVATE AW_FMT_EXTERNAL_FORMAT_ERROR FMT_STATIC_THOUSANDS_SEPARATOR=0)
target_link_libraries(fmt_x86 PRIVATE aw_crt_x86)
target_include_directories(fmt_x86 PUBLIC third_party/fmt/include)

file(GLOB_RECURSE AW_UI_X86_SRCS "src/aw-ui-x86/*.cpp")
if(AW_UI_X86_SRCS)
  add_library(aw_ui_x86 STATIC ${AW_UI_X86_SRCS})
  if(MINGW AND CMAKE_SIZEOF_VOID_P EQUAL 4 AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    set_source_files_properties(src/aw-ui-x86/objectupdate.cpp src/aw-ui-x86/scroll.cpp src/aw-ui-x86/window.cpp PROPERTIES COMPILE_OPTIONS "-msse2;-mfpmath=sse")
  endif()
  if(MSVC AND CMAKE_SIZEOF_VOID_P EQUAL 4)
    # Emit the external sscanf call observed in the original Win32 object.
    set_source_files_properties(src/aw-ui-x86/window.cpp PROPERTIES COMPILE_DEFINITIONS "_NO_CRT_STDIO_INLINE")
  endif()
  target_link_libraries(aw_ui_x86 INTERFACE aw_core_x86 aw_gfx_x86 aw_hk_x86)
  target_link_libraries(aw_ui_x86 PUBLIC fmt_x86)
  target_include_directories(aw_ui_x86 PUBLIC src include)
endif()

if(WIN32 AND CMAKE_SIZEOF_VOID_P EQUAL 4)
  enable_language(C)
  add_subdirectory(third_party/luajit)
endif()

# Target: aw_lua_x86
file(GLOB_RECURSE AW_LUA_X86_SRCS "src/aw-lua-x86/*.cpp")
if(AW_LUA_X86_SRCS)
  add_library(aw_lua_x86 STATIC ${AW_LUA_X86_SRCS})
  target_include_directories(aw_lua_x86 PUBLIC src include)
  if(TARGET luajit_x86)
    set_source_files_properties(src/aw-lua-x86/lj_cutils.cpp PROPERTIES COMPILE_DEFINITIONS AW_BUNDLED_LUAJIT)
    target_link_libraries(aw_lua_x86 PUBLIC luajit_x86)
  else()
    find_path(LUAJIT_INCLUDE_DIR luajit.h PATH_SUFFIXES luajit-2.1 luajit-2.0)
    if(LUAJIT_INCLUDE_DIR)
      target_include_directories(aw_lua_x86 PUBLIC "${LUAJIT_INCLUDE_DIR}")
    endif()
    find_library(LUAJIT_LIBRARY NAMES luajit-5.1 lua51)
    if(LUAJIT_LIBRARY)
      target_link_libraries(aw_lua_x86 INTERFACE "${LUAJIT_LIBRARY}")
    endif()
  endif()
  target_link_libraries(aw_lua_x86 PUBLIC fmt_x86 INTERFACE aw_ui_x86 aw_hk_x86 aw_gfx_x86 aw_core_x86)
endif()

# Target: aw_cheat_x86
file(GLOB_RECURSE AW_CHEAT_X86_SRCS "src/aw-cheat-x86/*.cpp")
if(AW_CHEAT_X86_SRCS)
  add_library(aw_cheat_x86 STATIC ${AW_CHEAT_X86_SRCS})
  target_include_directories(aw_cheat_x86 PUBLIC src include)
  target_link_libraries(aw_cheat_x86 PRIVATE fmt_x86)
endif()

# Target: csgo_sdk_x86
file(GLOB_RECURSE CSGO_SDK_X86_SRCS "src/csgo-sdk-x86/*.cpp")
if(CSGO_SDK_X86_SRCS)
  add_library(csgo_sdk_x86 STATIC ${CSGO_SDK_X86_SRCS})
  if(MINGW AND CMAKE_SIZEOF_VOID_P EQUAL 4 AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    set_source_files_properties(src/csgo-sdk-x86/mathlib.cpp PROPERTIES COMPILE_OPTIONS "-msse2;-mfpmath=sse")
  endif()
  target_include_directories(csgo_sdk_x86 PUBLIC src include)
  target_link_libraries(csgo_sdk_x86 INTERFACE aw_core_x86)
endif()

# Target: csgo_hk_x86
file(GLOB_RECURSE CSGO_HK_X86_SRCS "src/csgo-hk-x86/*.cpp")
if(CSGO_HK_X86_SRCS)
  add_library(csgo_hk_x86 STATIC ${CSGO_HK_X86_SRCS})
  target_include_directories(csgo_hk_x86 PUBLIC src include)
  target_link_libraries(csgo_hk_x86 PUBLIC aw_hk_x86)
endif()

# Target: csgo_ui_x86
file(GLOB_RECURSE CSGO_UI_X86_SRCS "src/csgo-ui-x86/*.cpp")
if(CSGO_UI_X86_SRCS)
  add_library(csgo_ui_x86 STATIC ${CSGO_UI_X86_SRCS})
  target_include_directories(csgo_ui_x86 PUBLIC src include)
  target_link_libraries(csgo_ui_x86 PUBLIC aw_ui_x86 csgo_sdk_x86 PRIVATE fmt_x86)
endif()

# Target: csgo_lua_x86
file(GLOB_RECURSE CSGO_LUA_X86_SRCS "src/csgo-lua-x86/*.cpp")
if(CSGO_LUA_X86_SRCS)
  add_library(csgo_lua_x86 STATIC ${CSGO_LUA_X86_SRCS})
  target_include_directories(csgo_lua_x86 PUBLIC src include)
  target_link_libraries(csgo_lua_x86 PUBLIC aw_lua_x86 csgo_sdk_x86 aw_cheat_x86)
endif()

# Target: csgo_x86
file(GLOB_RECURSE CSGO_X86_SRCS "src/csgo-x86/*.cpp")
if(CSGO_X86_SRCS)
  add_library(csgo_x86 SHARED ${CSGO_X86_SRCS})
  if(MSVC AND CMAKE_SIZEOF_VOID_P EQUAL 4)
    # target_link_options(csgo_x86 PRIVATE "/ENTRY:aw_csgo_threadmain")
  elseif(MINGW)
    set(initializer_layout "${CMAKE_CURRENT_SOURCE_DIR}/src/aw-crt-x86/deferred_initializers.ld")
    target_link_options(csgo_x86 PRIVATE "LINKER:-T,${initializer_layout}")
    set_property(TARGET csgo_x86 APPEND PROPERTY LINK_DEPENDS "${initializer_layout}")
  endif()
  if(MINGW AND CMAKE_SIZEOF_VOID_P EQUAL 4 AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    set_source_files_properties(
      src/csgo-x86/delaunay.cpp src/csgo-x86/numeric.cpp src/csgo-x86/triangle.cpp src/csgo-x86/vector2.cpp
      PROPERTIES COMPILE_OPTIONS "-msse2;-mfpmath=sse")
  endif()
  target_link_libraries(csgo_x86 PRIVATE fmt_x86 aw_core_x86 aw_net_x86 csgo_hk_x86 csgo_lua_x86 csgo_ui_x86)
  if(MSVC AND CMAKE_SIZEOF_VOID_P EQUAL 4)
    if(AW_PARTIAL_CRT)
      target_link_libraries(csgo_x86 PRIVATE
        legacy_stdio_definitions.lib
        aw_crt_x86
      )
    else()
      add_dependencies(csgo_x86 aw_x86_import_libs)
      target_link_options(csgo_x86 PRIVATE /NODEFAULTLIB)
      target_link_libraries(csgo_x86 PRIVATE
        aw_crt_x86
        libcmt.lib
        libvcruntime.lib
        libcpmt.lib
        legacy_stdio_definitions.lib
        ${AW_X86_IMPORT_LIBS}
      )
    endif()
  else()
    target_link_libraries(csgo_x86 PRIVATE aw_crt_x86)
  endif()
  target_include_directories(csgo_x86 PUBLIC src include)
endif()

# Target: devldr_x86
# DevLdr is the standalone loader executable. It consumes the reconstructed
# shared AW libraries rather than copying their CRT, UI, graphics, or STL code.
file(GLOB_RECURSE DEVLDR_X86_SRCS "src/devldr-x86/*.cpp")
if(DEVLDR_X86_SRCS AND WIN32 AND CMAKE_SIZEOF_VOID_P EQUAL 4)
  add_executable(devldr_x86 WIN32 ${DEVLDR_X86_SRCS})
  target_include_directories(devldr_x86 PRIVATE src include)
  target_link_libraries(devldr_x86 PRIVATE
    aw_ui_x86
    aw_gfx_x86
    aw_hk_x86
    aw_core_x86
    aw_crt_x86
    fmt_x86
    d3d9
    dwmapi
    psapi
    shcore
    ntdll
    legacy_stdio_definitions.lib
  )
  if(MINGW)
    set(initializer_layout "${CMAKE_CURRENT_SOURCE_DIR}/src/aw-crt-x86/deferred_initializers.ld")
    target_link_options(devldr_x86 PRIVATE -municode
      "LINKER:-T,${initializer_layout}")
    set_property(TARGET devldr_x86 APPEND PROPERTY
      LINK_DEPENDS "${initializer_layout}")
  elseif(MSVC)
    target_link_options(devldr_x86 PRIVATE /SUBSYSTEM:WINDOWS)
  endif()
endif()
