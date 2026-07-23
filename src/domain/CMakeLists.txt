add_library(structured_domain)
target_sources(structured_domain
    PUBLIC
    FILE_SET CXX_MODULES FILES structured_domain.cppm
)
target_link_libraries(structured_domain PUBLIC grid)
set_strict_target_flags(structured_domain)

add_gtest(structured_domain_test.cpp structured_domain)
