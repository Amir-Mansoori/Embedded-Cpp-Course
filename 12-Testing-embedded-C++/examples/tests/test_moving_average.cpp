#include <gtest/gtest.h>

#include "moving_average.hpp"

TEST(MovingAverage, IsZeroBeforeAnySample) {
    MovingAverage<4> avg;
    EXPECT_EQ(avg.average(), 0);
}

TEST(MovingAverage, AveragesOnlyTheSamplesSeenSoFar) {
    MovingAverage<4> avg;
    avg.add(10);
    EXPECT_EQ(avg.add(20), 15);   // not (10 + 20 + 0 + 0) / 4
}

TEST(MovingAverage, ForgetsSamplesOlderThanTheWindow) {
    MovingAverage<2> avg;
    avg.add(100);
    avg.add(0);
    EXPECT_EQ(avg.add(0), 0);
}

TEST(MovingAverage, HandlesNegativeValues) {
    MovingAverage<3> avg;
    avg.add(-30);
    avg.add(0);
    EXPECT_EQ(avg.add(30), 0);
}
