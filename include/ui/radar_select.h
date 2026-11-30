#pragma once

#include <cstddef>
#include <cstdint>

/**
 * Choosing a plane with keys (pure logic, unit-tested in test/test_radar).
 * Points are screen positions of everything drawn: symbols inside the ring and
 * rim dots for traffic beyond it.
 */
namespace ui::radar::select {

struct Point {
  int16_t x;
  int16_t y;
};

enum class Dir : uint8_t { Up, Down, Left, Right };

/**
 * The point to move to from (from_x, from_y) in direction `dir`: only points
 * within 45 degrees of the direction count, and the closest wins, sideways
 * distance counting twice (so Up takes the plane above, not one far off to
 * the side). `skip` (the selected point, or -1) is never chosen.
 * Returns the index into `pts`, or -1 when nothing lies that way.
 */
int pickInDirection(const Point* pts, size_t n, int from_x, int from_y,
                    Dir dir, int skip);

/**
 * Next in nearest-first order: `dist` holds each candidate's distance from
 * the radar centre. Returns the candidate after `current` (wrapping), or the
 * nearest when `current` is -1. Ties keep index order. -1 when n == 0.
 */
int nextByDistance(const float* dist, size_t n, int current);

}  // namespace ui::radar::select
