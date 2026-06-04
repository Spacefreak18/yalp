add_executable(test_write_ld test_write_ld.c)

target_link_libraries(test_write_ld PRIVATE yalp::yalp)

set_target_properties(test_write_ld PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)

add_test(NAME write_single_channel  COMMAND test_write_ld single)
add_test(NAME write_multi_channel   COMMAND test_write_ld multi)
add_test(NAME write_f32_channel     COMMAND test_write_ld f32)
