add_library(field)
target_sources(field
    PUBLIC
    FILE_SET CXX_MODULES FILES field.cppm
)
target_link_libraries(field PUBLIC mdspan::mdspan)
set_strict_target_flags(field)

add_library(field_io)
target_sources(field_io
    PUBLIC
    FILE_SET CXX_MODULES FILES field_io.cppm
)
target_link_libraries(field_io PUBLIC field hdf5_helpers)
set_strict_target_flags(field_io)

add_gtest(field_test.cpp field)
add_gtest(field_io_test.cpp field_io)