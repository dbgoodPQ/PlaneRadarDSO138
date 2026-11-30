#pragma once

/**
 * Does a looked-up route fit where the plane is and where it is heading?
 *
 * The route database (adsbdb) gives the route a flight number usually flies,
 * not today's flight plan, so it is often stale. A route is shown only when
 * the plane lies near the great circle between the two airports, between
 * them, and (in flight, away from both airports) heading roughly towards the
 * destination. Pure maths: no Arduino, unit tested on the PC.
 */
namespace services::route_check {

struct Point {
  float lat;
  float lon;
};

struct PlaneState {
  Point pos;
  float track_deg;  // over the ground, 0 = north
  float gs_knots;
  bool on_ground;
};

/** True when the origin -> destination route fits the plane. */
bool plausible(Point origin, Point destination, const PlaneState& plane);

}  // namespace services::route_check
