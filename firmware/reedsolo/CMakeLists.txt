
add_library(reed_solomon STATIC
    fec.c
    init_rs_char.c
    encode_rs_char.c
    decode_rs_char.c
)

target_include_directories(reed_solomon PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_compile_options(reed_solomon PRIVATE
    -Wall
    -Wextra
    $<$<CONFIG:Release>:-Os>
    $<$<CONFIG:Debug>:-g>     
)
