// P8-03: UI frame timing - the VBlank intervals the soak test reports.

#include "app/FrameMeter.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

using devildj::app::FrameMeter;
using Catch::Matchers::WithinAbs;

TEST_CASE("Frame meter: intervals, the 99th percentile, slow frames, and take() starts again", "[app][frames]")
{
    FrameMeter m;
    CHECK(m.take().frames == 0);
    double t = 1000.0;
    m.frame(t); // the first frame only starts the clock
    for (int i = 0; i < 98; ++i)
        m.frame(t += 16.0);
    m.frame(t += 40.0); // a missed frame (2.5 x)
    m.frame(t += 30.0); // 1.9 x is the line: 30.4
    const auto s = m.take();
    CHECK(s.frames == 100);
    CHECK_THAT(s.maxMs, WithinAbs(40.0, 1e-9));
    CHECK(s.slow == 1);
    CHECK_THAT(s.meanMs, WithinAbs((98.0 * 16.0 + 40.0 + 30.0) / 100.0, 1e-9));
    CHECK_THAT(s.p99Ms, WithinAbs(40.0, 1e-9));
    CHECK(m.take().frames == 0); // started again
    m.frame(t += 16.0);
    CHECK(m.take().frames == 1); // the clock kept running across take()
}

TEST_CASE("Frame meter: keeps the last 8,192 intervals", "[app][frames]")
{
    FrameMeter m;
    double t = 0.0;
    for (int i = 0; i < 20000; ++i)
        m.frame(t += 10.0);
    CHECK(m.take().frames == 8192);
}
