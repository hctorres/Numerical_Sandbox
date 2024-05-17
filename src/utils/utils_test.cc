#include "utils.h"

#include <gtest/gtest.h>

#include <vector>

using namespace numerical_sandbox;

TEST(UtilsTest, Linspace) {
  EXPECT_EQ(linspace<double>(0.0, 1.0, 2), std::vector<double>({0.0, 1.0}));

  EXPECT_EQ(linspace<double>(0.0, 1.0, 3),
            std::vector<double>({0.0, 0.5, 1.0}));
}