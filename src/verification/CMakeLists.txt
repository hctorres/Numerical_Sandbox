add_library(verification)
target_sources(verification
    PUBLIC
    FILE_SET CXX_MODULES FILES verification.cppm
)
# field for the measured quantity, grid for the geometry the norms weight by.
# Deliberately NOT the operators: this module measures fields and knows nothing
# about what produced them.
target_link_libraries(verification PUBLIC field grid)
set_strict_target_flags(verification)

add_gtest(verification_test.cpp verification)
