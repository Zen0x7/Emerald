#include <emerald/version.hpp>

#include <gtest/gtest.h>

TEST(Version, MatchesCMakeSingleSourceOfTruth) {
    EXPECT_EQ(emerald::major(), EMERALD_VERSION_MAJOR);
    EXPECT_EQ(emerald::minor(), EMERALD_VERSION_MINOR);
    EXPECT_EQ(emerald::patch(), EMERALD_VERSION_PATCH);
    EXPECT_EQ(emerald::packed(),
              EMERALD_VERSION_MAJOR * 10000 +
                  EMERALD_VERSION_MINOR * 100 +
                  EMERALD_VERSION_PATCH);
    EXPECT_STREQ(emerald::version().string, EMERALD_VERSION);
}

TEST(Version, HeaderIsSelfContained) {
    EXPECT_TRUE(emerald::packed() > 0);
}
