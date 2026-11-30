#include "services/route_check.h"

#include <cmath>

namespace services::route_check {

namespace {

constexpr double kEarthRadiusKm = 6371.0;
constexpr double kDegToRad = M_PI / 180.0;

/** Off-route tolerance: this much, or this share of the route length. */
constexpr double kMinToleranceKm = 150.0;
constexpr double kToleranceShare = 0.15;
/** Routes shorter than this (e.g. origin = destination) are not judged. */
constexpr double kMinRouteKm = 10.0;

/** The heading test is skipped this close to either airport (climb-out,
 *  holding and approach turns), on the ground and below this speed. */
constexpr double kNearAirportKm = 80.0;
constexpr float kMinHeadingSpeedKnots = 100.0f;
/** Largest track vs bearing-to-destination difference still accepted. */
constexpr double kMaxHeadingErrorDeg = 70.0;

struct Vec {
  double x, y, z;
};

Vec toVec(Point p) {
  const double lat = p.lat * kDegToRad;
  const double lon = p.lon * kDegToRad;
  return {cos(lat) * cos(lon), cos(lat) * sin(lon), sin(lat)};
}

double dot(const Vec& a, const Vec& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

Vec cross(const Vec& a, const Vec& b) {
  return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

double norm(const Vec& v) { return sqrt(dot(v, v)); }

/** Great-circle angle (radians) between two unit vectors. */
double angle(const Vec& a, const Vec& b) { return atan2(norm(cross(a, b)), dot(a, b)); }

/** Initial great-circle bearing (degrees, 0 = north) from `from` to `to`. */
double bearingDeg(Point from, Point to) {
  const double lat1 = from.lat * kDegToRad;
  const double lat2 = to.lat * kDegToRad;
  const double dlon = (to.lon - from.lon) * kDegToRad;
  const double y = sin(dlon) * cos(lat2);
  const double x = cos(lat1) * sin(lat2) - sin(lat1) * cos(lat2) * cos(dlon);
  return atan2(y, x) / kDegToRad;
}

/** Absolute difference of two headings, 0..180. */
double headingDiffDeg(double a, double b) {
  double d = fmod(fabs(a - b), 360.0);
  return d > 180.0 ? 360.0 - d : d;
}

}  // namespace

bool plausible(Point origin, Point destination, const PlaneState& plane) {
  const Vec a = toVec(origin);
  const Vec b = toVec(destination);
  const Vec p = toVec(plane.pos);

  const double route_km = angle(a, b) * kEarthRadiusKm;
  if (route_km < kMinRouteKm) {
    return true;  // no direction to judge against
  }
  double tolerance_km = route_km * kToleranceShare;
  if (tolerance_km < kMinToleranceKm) {
    tolerance_km = kMinToleranceKm;
  }

  // Distance off the great circle through both airports.
  Vec n = cross(a, b);
  const double n_len = norm(n);
  n = {n.x / n_len, n.y / n_len, n.z / n_len};
  const double side = dot(p, n);
  const double cross_km = fabs(asin(side)) * kEarthRadiusKm;
  if (cross_km > tolerance_km) {
    return false;
  }

  // Position along the route (0 at the origin, route_km at the destination):
  // the plane's foot point on the great circle, measured from the origin.
  const Vec foot = {p.x - side * n.x, p.y - side * n.y, p.z - side * n.z};
  const double along_km = atan2(dot(cross(a, foot), n), dot(a, foot)) * kEarthRadiusKm;
  if (along_km < -tolerance_km || along_km > route_km + tolerance_km) {
    return false;
  }

  // Heading towards the destination (cruise only).
  const double from_origin_km = angle(a, p) * kEarthRadiusKm;
  const double to_dest_km = angle(p, b) * kEarthRadiusKm;
  if (plane.on_ground || plane.gs_knots < kMinHeadingSpeedKnots ||
      from_origin_km < kNearAirportKm || to_dest_km < kNearAirportKm) {
    return true;
  }
  return headingDiffDeg(plane.track_deg, bearingDeg(plane.pos, destination)) <=
         kMaxHeadingErrorDeg;
}

}  // namespace services::route_check
