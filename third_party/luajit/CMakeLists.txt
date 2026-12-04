# Win32/x86 sources from the original static library. The host tools generate
# both the COFF object and the C tables that use its bytecode entry offsets.
set(src "${CMAKE_CURRENT_SOURCE_DIR}/src")
set(gen "${CMAKE_CURRENT_BINARY_DIR}")
set(dynasm "${CMAKE_CURRENT_SOURCE_DIR}/dynasm")
file(GLOB host_sources "${src}/host/buildvm*.c")
file(GLOB host_headers "${src}/*.h" "${src}/host/*.h" "${dynasm}/*.h")

if(CMAKE_CROSSCOMPILING)
  set(LUAJIT_HOST_CC "cc" CACHE STRING "Host C compiler able to build and run 32-bit x86 executables")
  set(minilua "${gen}/minilua")
  set(buildvm "${gen}/buildvm")
  add_custom_command(OUTPUT "${minilua}"
    COMMAND ${LUAJIT_HOST_CC} -m32 -O2 "${src}/host/minilua.c" -o "${minilua}" -lm
    DEPENDS "${src}/host/minilua.c" VERBATIM)
  add_custom_command(OUTPUT "${buildvm}"
    COMMAND ${LUAJIT_HOST_CC} -m32 -O2 -DLUAJIT_OS=LUAJIT_OS_WINDOWS
            "-I${src}" "-I${gen}" ${host_sources} -o "${buildvm}" -lm
    DEPENDS "${gen}/buildvm_arch.h" ${host_sources} ${host_headers} VERBATIM)
else()
  add_executable(luajit_minilua "${src}/host/minilua.c")
  add_executable(luajit_buildvm ${host_sources} "${gen}/buildvm_arch.h")
  if(MSVC)
    # Host generators use the ordinary MSVC CRT rather than the freestanding
    # stdio declarations used by the target LuaJIT archive.
    target_compile_options(luajit_minilua PRIVATE /U_NO_CRT_STDIO_INLINE)
    target_compile_options(luajit_buildvm PRIVATE /U_NO_CRT_STDIO_INLINE)
  endif()
  target_include_directories(luajit_buildvm PRIVATE "${src}" "${gen}")
  set(minilua luajit_minilua)
  set(buildvm luajit_buildvm)
endif()

add_custom_command(OUTPUT "${gen}/buildvm_arch.h"
  COMMAND ${minilua} "${dynasm}/dynasm.lua" -LN -D WIN -D JIT -D FFI
          -o "${gen}/buildvm_arch.h" "${src}/vm_x86.dasc"
  DEPENDS ${minilua} "${src}/vm_x86.dasc" "${dynasm}/dynasm.lua" "${dynasm}/dasm_x86.lua" VERBATIM)

# The generator assigns fast-function IDs in this order, including the
# libraries whose registration code was discarded by the original linker.
set(lib_defs base math bit string table io os package debug jit ffi buffer)
list(TRANSFORM lib_defs REPLACE "^(.+)$" "${src}/lib_\\1.c")
foreach(mode bcdef ffdef libdef recdef folddef)
  if(mode STREQUAL "folddef")
    set(inputs "${src}/lj_opt_fold.c")
  else()
    set(inputs ${lib_defs})
  endif()
  set(output "${gen}/lj_${mode}.h")
  add_custom_command(OUTPUT "${output}"
    COMMAND ${buildvm} -m ${mode} -o "${output}" ${inputs}
    DEPENDS ${buildvm} ${inputs} VERBATIM)
  list(APPEND tables "${output}")
endforeach()

set(vm "${gen}/lj_vm_x86.obj")
add_custom_command(OUTPUT "${vm}"
  COMMAND ${buildvm} -m peobj -o "${vm}" DEPENDS ${buildvm} VERBATIM)
set_source_files_properties("${vm}" PROPERTIES EXTERNAL_OBJECT TRUE)

file(GLOB core_sources "${src}/lj_*.c")
add_library(luajit_x86 STATIC ${core_sources}
  src/lib_aux.c src/lib_base.c src/lib_bit.c src/lib_buffer.c src/lib_debug.c
  src/lib_ffi.c src/lib_math.c src/lib_string.c src/lib_table.c ${tables} "${vm}")
target_include_directories(luajit_x86 PUBLIC "${src}" PRIVATE "${gen}")
target_link_libraries(luajit_x86 PRIVATE aw_crt_x86)
if(MSVC)
  set(memory_include "/FI${CMAKE_CURRENT_SOURCE_DIR}/win32_memory.h")
  set(library_include "/FI${CMAKE_CURRENT_SOURCE_DIR}/win32_library.h")
else()
  set(memory_include "-include;${CMAKE_CURRENT_SOURCE_DIR}/win32_memory.h")
  set(library_include "-include;${CMAKE_CURRENT_SOURCE_DIR}/win32_library.h")
endif()
set_source_files_properties(src/lj_alloc.c src/lj_ccallback.c src/lj_mcode.c
  PROPERTIES COMPILE_OPTIONS "${memory_include}")
set_source_files_properties(src/lj_prng.c src/lj_clib.c
  PROPERTIES COMPILE_OPTIONS "${library_include}")
if(MSVC)
  target_compile_options(luajit_x86 PRIVATE /arch:SSE2 /Gy)
  target_compile_definitions(luajit_x86 PRIVATE _CRT_SECURE_NO_WARNINGS)
else()
  target_compile_options(luajit_x86 PRIVATE -msse2 -mfpmath=sse -fno-strict-aliasing)
endif()
