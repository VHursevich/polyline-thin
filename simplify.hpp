#pragma once
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>
#include <vector>
struct Point {
  double x, y;
};
inline double distance_to(Point p, Point a, Point b) {
  double x = b.x - a.x, y = b.y - a.y, len = x * x + y * y;
  double f =
      len == 0 ? 0
               : std::clamp(((p.x - a.x) * x + (p.y - a.y) * y) / len, 0., 1.);
  return std::hypot(p.x - a.x - f * x, p.y - a.y - f * y);
}
inline std::vector<Point> simplify(const std::vector<Point> &points,
                                   double tolerance) {
  if (!std::isfinite(tolerance) || tolerance < 0)
    throw std::invalid_argument("tolerance");
  if (points.size() < 3)
    return points;
  std::vector<bool> keep(points.size());
  keep.front() = keep.back() = true;
  std::vector<std::pair<size_t, size_t>> pending = {{0, points.size() - 1}};
  while (!pending.empty()) {
    auto [a, b] = pending.back();
    pending.pop_back();
    size_t split = a;
    double worst = tolerance;
    for (size_t i = a + 1; i < b; ++i) {
      double d = distance_to(points[i], points[a], points[b]);
      if (d > worst) {
        split = i;
        worst = d;
      }
    }
    if (split != a) {
      keep[split] = true;
      pending.emplace_back(a, split);
      pending.emplace_back(split, b);
    }
  }
  std::vector<Point> result;
  for (size_t i = 0; i < points.size(); ++i)
    if (keep[i])
      result.push_back(points[i]);
  return result;
}
