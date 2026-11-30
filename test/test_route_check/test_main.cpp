// Route plausibility: does the looked-up origin -> destination fit the plane?

#include <unity.h>

#include "services/route_check.h"

// The unit under test, built straight into this test binary.
#include "../../src/services/route_check.cpp"

namespace rc = services::route_check;
using rc::PlaneState;
using rc::Point;

namespace {

constexpr Point kYul = {45.4706f, -73.7408f};   // Montreal
constexpr Point kYyz = {43.6777f, -79.6248f};   // Toronto
constexpr Point kLhr = {51.4700f, -0.4543f};    // London Heathrow
constexpr Point kYvr = {49.1939f, -123.1844f};  // Vancouver

PlaneState cruise(float lat, float lon, float track) {
  return {{lat, lon}, track, 450.0f, false};
}

}  // namespace

void setUp() {}
void tearDown() {}

void test_on_route_heading_to_destination() {
  // Halfway YUL -> YYZ (near Kingston), flying west-south-west.
  TEST_ASSERT_TRUE(rc::plausible(kYul, kYyz, cruise(44.6f, -76.6f, 245.0f)));
}

void test_reversed_route_rejected() {
  // Same position, but the plane flies YYZ -> YUL (heading east-north-east).
  TEST_ASSERT_FALSE(rc::plausible(kYul, kYyz, cruise(44.6f, -76.6f, 65.0f)));
}

void test_far_off_route_rejected() {
  // Over Vancouver with a YUL -> YYZ route.
  TEST_ASSERT_FALSE(rc::plausible(kYul, kYyz, cruise(49.2f, -123.0f, 245.0f)));
}

void test_beyond_destination_rejected() {
  // On the YUL -> YYZ line but ~480 km past Toronto.
  TEST_ASSERT_FALSE(rc::plausible(kYul, kYyz, cruise(42.5f, -85.5f, 245.0f)));
}

void test_long_haul_wide_tolerance() {
  // YVR -> LHR over Hudson Bay, well north of a straight line on a flat map
  // but close to the great circle; heading north-east.
  TEST_ASSERT_TRUE(rc::plausible(kYvr, kLhr, cruise(60.0f, -95.0f, 60.0f)));
  // Same flight, ~880 km off the great circle: still inside 15% of 7600 km.
  TEST_ASSERT_TRUE(rc::plausible(kYvr, kLhr, cruise(55.0f, -95.0f, 60.0f)));
}

void test_heading_ignored_near_airports_and_on_ground() {
  // Climbing out of YUL in the wrong direction (departure turn).
  TEST_ASSERT_TRUE(rc::plausible(kYul, kYyz, cruise(45.6f, -73.4f, 60.0f)));
  // Taxiing at Montreal.
  const PlaneState taxi = {{45.47f, -73.74f}, 90.0f, 15.0f, true};
  TEST_ASSERT_TRUE(rc::plausible(kYul, kYyz, taxi));
  // Slow (e.g. holding) mid-route: heading not judged.
  PlaneState slow = cruise(44.6f, -76.6f, 65.0f);
  slow.gs_knots = 80.0f;
  TEST_ASSERT_TRUE(rc::plausible(kYul, kYyz, slow));
}

void test_same_airport_not_judged() {
  TEST_ASSERT_TRUE(rc::plausible(kYul, kYul, cruise(10.0f, 10.0f, 0.0f)));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_on_route_heading_to_destination);
  RUN_TEST(test_reversed_route_rejected);
  RUN_TEST(test_far_off_route_rejected);
  RUN_TEST(test_beyond_destination_rejected);
  RUN_TEST(test_long_haul_wide_tolerance);
  RUN_TEST(test_heading_ignored_near_airports_and_on_ground);
  RUN_TEST(test_same_airport_not_judged);
  return UNITY_END();
}
