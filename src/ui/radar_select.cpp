#include "ui/radar_select.h"

#include <cstdlib>

namespace ui::radar::select {

int pickInDirection(const Point* pts, size_t n, int from_x, int from_y,
                    Dir dir, int skip) {
  int best = -1;
  long best_score = 0;
  for (size_t i = 0; i < n; ++i) {
    if (static_cast<int>(i) == skip) {
      continue;
    }
    const int dx = pts[i].x - from_x;
    const int dy = pts[i].y - from_y;  // screen y grows downwards
    int along = 0;
    int side = 0;
    switch (dir) {
      case Dir::Up:
        along = -dy;
        side = dx;
        break;
      case Dir::Down:
        along = dy;
        side = dx;
        break;
      case Dir::Left:
        along = -dx;
        side = dy;
        break;
      case Dir::Right:
      default:
        along = dx;
        side = dy;
        break;
    }
    side = std::abs(side);
    if (along <= 0 || side > along) {
      continue;  // behind, or more than 45 degrees off
    }
    const long score = static_cast<long>(along) + 2L * side;
    if (best < 0 || score < best_score) {
      best = static_cast<int>(i);
      best_score = score;
    }
  }
  return best;
}

int nextByDistance(const float* dist, size_t n, int current) {
  if (n == 0) {
    return -1;
  }
  // Order is (distance, index); find the smallest key after current's key.
  auto after = [&](size_t a, size_t b) {  // key(a) > key(b)
    return dist[a] > dist[b] || (dist[a] == dist[b] && a > b);
  };
  int best = -1;
  int first = 0;
  for (size_t i = 1; i < n; ++i) {
    if (after(static_cast<size_t>(first), i)) {
      first = static_cast<int>(i);
    }
  }
  if (current < 0 || current >= static_cast<int>(n)) {
    return first;
  }
  for (size_t i = 0; i < n; ++i) {
    if (!after(i, static_cast<size_t>(current))) {
      continue;
    }
    if (best < 0 || after(static_cast<size_t>(best), i)) {
      best = static_cast<int>(i);
    }
  }
  return best >= 0 ? best : first;  // wrap to the nearest
}

}  // namespace ui::radar::select
