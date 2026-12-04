cmake_minimum_required(VERSION 3.20)
project(csgo_x86_reversed LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Original library decomposition observed in csgo-x86.map (32-bit x86 MSVC):
# Third-party dependencies:
#   - luajit-x86 (62 C translation units and one generated x86 VM object)
#   - fmt-x86 (fmtlib v9)

# Target: aw_crt_x86
file(GLOB_RECURSE AW_CRT_X86_SRCS "src/aw-crt-x86/*.cpp")
# The hosted runtime supplies these symbols and walks its initializer table.
list(REMOVE_ITEM AW_CRT_X86_SRCS
  "${CMAKE_CURRENT_SOURCE_DIR}/src/aw-crt-x86/freestanding/atexit.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/aw-crt-x86/freestanding/initializer_bounds.cpp")
set_source_files_properties(src/aw-crt-x86/crtinit.cpp PROPERTIES COMPILE_DEFINITIONS AW_HOSTED_CRT)
if(AW_CRT_X86_SRCS)
  add_library(aw_crt_x86 STATIC ${AW_CRT_X86_SRCS})
  if(WIN32)
    target_link_libraries(aw_crt_x86 PRIVATE ntdll)
  endif()
  if(WIN32 AND CMAKE_SIZEOF_VOID_P EQUAL 4)
    if(MSVC)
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
  if(MINGW AND CMAKE_SIZEOF_VOID_P EQUAL 4 AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    set_source_files_properties(
      src/csgo-x86/delaunay.cpp src/csgo-x86/numeric.cpp src/csgo-x86/triangle.cpp src/csgo-x86/vector2.cpp
      PROPERTIES COMPILE_OPTIONS "-msse2;-mfpmath=sse")
  endif()
  target_link_libraries(csgo_x86 PRIVATE fmt_x86 aw_net_x86 csgo_hk_x86 csgo_lua_x86)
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
  )
  if(MINGW)
    target_link_options(devldr_x86 PRIVATE -municode)
  elseif(MSVC)
    target_link_options(devldr_x86 PRIVATE /SUBSYSTEM:WINDOWS)
  endif()
endif()
