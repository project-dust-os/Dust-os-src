project(kernel LANGUAGES C ASM)

set(DUST_SOURCE_FILE
      ${CMAKE_SOURCE_DIR}/arch/amd64/entry.S
      main.c
)

add_executable(${PROJECT_NAME}
      ${DUST_SOURCE_FILE}
)

target_include_directories(${PROJECT_NAME} PRIVATE
      ${CMAKE_CURRENT_SOURCE_DIR}/
      ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_compile_options(${PROJECT_NAME} PRIVATE
      --target=x86_64-none-elf
      -Wall
      -Wextra
      -Werror
      -Wpedantic
      -ffreestanding
      -fno-pic
      -fno-pie
      -fno-stack-protector
      -mno-red-zone
      -O2
)

target_link_options(${PROJECT_NAME} PRIVATE
      --target=x86_64-none-elf
      -fuse-ld=lld
      -nostdlib
      -Wl,-T,${CMAKE_SOURCE_DIR}/arch/amd64/elf64.ld
      -Wl,--build-id=none
)

set_target_properties(${PROJECT_NAME} PROPERTIES
      C_STANDARD 23
      C_STANDARD_REQUIRED ON
      C_EXTENSIONS OFF
      SUFFIX ".elf"
)
