

add_library(sha256 STATIC
    sha256.c
)

target_include_directories(sha256 PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_compile_options(sha256 PRIVATE
    -Wall
    -Wextra
    $<$<CONFIG:Release>:-Os>
    $<$<CONFIG:Debug>:-g>     
)
