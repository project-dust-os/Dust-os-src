project(bootmgr LANGUAGES C)

set(DUST_SOURCE_FILE
      src/efi.c
      lib/fmt.c
      lib/acpi.c
      drivers/gop.c
      drivers/serial.c
      src/sys/handoff.c
      src/mm/mmap.c
)

add_executable(${PROJECT_NAME}
      ${DUST_SOURCE_FILE}
)

target_include_directories(${PROJECT_NAME} PRIVATE
      ${CMAKE_CURRENT_SOURCE_DIR}
      ${CMAKE_CURRENT_SOURCE_DIR}/inc
      ${CMAKE_CURRENT_SOURCE_DIR}/src
      ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_compile_definitions(${PROJECT_NAME} PRIVATE
      GNU_EFI_USE_MS_ABI
)

target_compile_options(${PROJECT_NAME} PRIVATE
      --target=x86_64-w64-windows-gnu
      -Wall
      -Wextra
      -Werror
      -Wpedantic
      -ffreestanding
      -O3
      -mno-red-zone
      -fno-stack-protector
)

target_link_options(${PROJECT_NAME} PRIVATE
      --target=x86_64-w64-windows-gnu
      -fuse-ld=bfd
      -nostdlib
      -Wl,--subsystem,10
      -Wl,-e,efi_main
      -Wl,--no-insert-timestamp
)

set_target_properties(${PROJECT_NAME} PROPERTIES
      C_STANDARD 23
      C_STANDARD_REQUIRED ON
      C_EXTENSIONS OFF
      SUFFIX ".efi"
)
