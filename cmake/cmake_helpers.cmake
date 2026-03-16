# cmake_helpers.cmake
# General CMake helper functions

function(set_strict_target_flags target)
    if(TARGET ${target})
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()
endfunction()
