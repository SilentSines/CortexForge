# Startup sources
# C files shared between ARM and GCC
set(STARTUP_SOURCE
    ${CMAKE_CURRENT_LIST_DIR}/stm32l4xx_it.c
    ${CMAKE_CURRENT_LIST_DIR}/system_stm32l4xx.c
)

# Compiler-specific startup assembly
if(COMPILER_TYPE STREQUAL "GCC")
    set(STARTUP_ASM ${CMAKE_CURRENT_LIST_DIR}/GCC/startup_stm32l451xx.s)
    list(APPEND STARTUP_SOURCE
        ${CMAKE_CURRENT_LIST_DIR}/GCC/syscalls.c
        ${CMAKE_CURRENT_LIST_DIR}/GCC/sysmem.c
    )
else()
    set(STARTUP_ASM ${CMAKE_CURRENT_LIST_DIR}/ARM/startup_stm32l451xx.s)
endif()
