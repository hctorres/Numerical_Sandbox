add_library(field)
target_sources(field 
    PUBLIC 
    FILE_SET CXX_MODULES FILES field.cppm
)
#target_link_libraries(field PUBLIC something_else)

add_gtest(field_test.cpp field)