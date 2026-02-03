#include "domain.h"

#include <gtest/gtest.h>

#include <vector>

using namespace numerical_sandbox;

TEST(DomainTest, Constructor) {
  StructuredDomain<1>(0, 1, 10);
  SUCCEED();
}
