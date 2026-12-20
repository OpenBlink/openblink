# SPDX-License-Identifier: BSD-3-Clause
cmake_minimum_required(VERSION 3.20)
project(OpenBlinkProtocolTests LANGUAGES C)

enable_testing()
add_executable(protocol_test protocol_test.c ../../src/protocol.c)
set_target_properties(protocol_test PROPERTIES
  C_STANDARD 99 C_STANDARD_REQUIRED YES C_EXTENSIONS NO)
target_include_directories(protocol_test PRIVATE ../../include)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(protocol_test PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME blink_v1_protocol COMMAND protocol_test)

add_executable(slot_test slot_test.c ../../src/openblink.c ../../src/protocol.c)
set_target_properties(slot_test PROPERTIES
  C_STANDARD 99 C_STANDARD_REQUIRED YES C_EXTENSIONS NO)
target_include_directories(slot_test PRIVATE ../../include)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(slot_test PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME blink_slots COMMAND slot_test)

add_executable(vm_reload_test vm_reload_test.c)
set_target_properties(vm_reload_test PROPERTIES
  C_STANDARD 99 C_STANDARD_REQUIRED YES C_EXTENSIONS NO)
target_include_directories(vm_reload_test PRIVATE ../../src)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(vm_reload_test PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME blink_vm_reload COMMAND vm_reload_test)
