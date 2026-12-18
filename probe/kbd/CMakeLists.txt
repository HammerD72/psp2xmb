# kbdprobe.suprx: logs what a *main plugin in SceShell sees from a Bluetooth
# keyboard (sceHidKeyboard*) and the pad. Standalone: no kernel helper, no paf.
cmake_minimum_required(VERSION 3.15)

if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
  if(DEFINED ENV{VITASDK})
    set(CMAKE_TOOLCHAIN_FILE "$ENV{VITASDK}/share/vita.toolchain.cmake" CACHE PATH "VitaSDK toolchain")
  else()
    message(FATAL_ERROR "Set VITASDK first.")
  endif()
endif()

project(kbdprobe LANGUAGES C)
include("$ENV{VITASDK}/share/vita.cmake" REQUIRED)

add_executable(kbdprobe kbdprobe.c)
target_compile_options(kbdprobe PRIVATE -std=gnu11 -Wall -Wextra -O2 -fno-builtin)
set_target_properties(kbdprobe PROPERTIES LINK_FLAGS "-nostdlib -Wl,-q")
target_link_libraries(kbdprobe
  SceLibKernel_stub
  SceIofilemgr_stub
  SceKernelThreadMgr_stub
  SceCtrl_stub
  SceHid_stub
  gcc)
vita_create_self(kbdprobe.suprx kbdprobe CONFIG "${CMAKE_CURRENT_SOURCE_DIR}/kbdprobe.yml" UNSAFE)
