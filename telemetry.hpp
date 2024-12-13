#pragma once
#include "simplify.hpp"
#include <cstdint>

namespace telemetry {
struct Fix {
  std::int64_t ms;
  Point p;
  bool pin;
};
using Track = std::vector<Fix>;
using Indices = std::vector<size_t>;
enum class Metric { spatial, timed };
enum class Algorithm { greedy, optimal };

inline Point interpolate(const Fix &a, const Fix &b, std::int64_t ms) {
  double fraction = double(ms - a.ms) / double(b.ms - a.ms);
  return {a.p.x + (b.p.x - a.p.x) * fraction,
          a.p.y + (b.p.y - a.p.y) * fraction};
}

inline double error(const Fix &a, const Fix &b, const Fix &sample,
                    Metric metric) {
  if (metric == Metric::spatial)
    return distance_to(sample.p, a.p, b.p);
  Point predicted = interpolate(a, b, sample.ms);
  return std::hypot(sample.p.x - predicted.x, sample.p.y - predicted.y);
}

// Every anchor and each side of a gap becomes a required endpoint. A
// contiguous pair straddling a gap has no discarded observations between it.
inline Indices endpoints(const Track &rows, std::int64_t gap) {
  if (rows.empty() || gap <= 0)
    throw std::invalid_argument(
        "provide a nonempty track and positive gap threshold");
  Indices out;
  for (size_t i = 0; i < rows.size(); ++i) {
    auto row = rows[i];
    if (row.ms < 0 || (i && rows[i - 1].ms >= row.ms) ||
        !std::isfinite(row.p.x) || !std::isfinite(row.p.y) ||
        std::abs(row.p.x) > 1e9 || std::abs(row.p.y) > 1e9)
      throw std::invalid_argument("invalid coordinates or timestamp order");
  }
  for (size_t i = 0; i < rows.size(); ++i) {
    if (!i || i + 1 == rows.size() || rows[i].pin ||
        rows[i].ms - rows[i - 1].ms > gap || rows[i + 1].ms - rows[i].ms > gap)
      out.push_back(i);
  }
  return out;
}

inline Indices split(const Track &track, size_t start, size_t end,
                     Metric metric, double tolerance) {
  Indices kept;
  std::vector<std::pair<size_t, size_t>> pending = {{start, end}};
  while (!pending.empty()) {
    auto [a, b] = pending.back();
    pending.pop_back();
    double worst = tolerance;
    size_t index = a;
    for (size_t k = a + 1; k < b; ++k) {
      double value = error(track[a], track[b], track[k], metric);
      if (value > worst) {
        worst = value;
        index = k;
      }
    }
    if (index == a)
      kept.push_back(b);
    else {
      pending.emplace_back(index, b);
      pending.emplace_back(a, index);
    }
  }
  return kept;
}

inline Indices minimum(const Track &track, size_t start, size_t end,
                       Metric metric, double tolerance) {
  const size_t count = end - start + 1;
  if (count > 1200)
    throw std::invalid_argument(
        "optimal mode accepts at most 1200 points between required endpoints");
  // Forward-only graph: a shortcut is legal iff every original observation
  // on the skipped interval meets the requested bound. Generate edges lazily.
  Indices cost(count, count), parent(count);
  cost[0] = 0;
  for (size_t j = 1; j < count; ++j) {
    for (size_t i = 0; i < j; ++i) {
      if (cost[i] + 1 >= cost[j])
        continue;
      bool ok = true;
      for (size_t k = i + 1; k < j; ++k)
        if (error(track[start + i], track[start + j], track[start + k],
                  metric) > tolerance) {
          ok = false;
          break;
        }
      if (ok) {
        cost[j] = cost[i] + 1;
        parent[j] = i;
        if (!i)
          break;
      }
    }
  }
  Indices kept;
  for (size_t j = count - 1; j; j = parent[j])
    kept.push_back(start + j);
  std::reverse(kept.begin(), kept.end());
  return kept;
}

inline Indices encode(const Track &track, Metric metric, double tolerance,
                      std::int64_t gap, Algorithm mode) {
  if (!std::isfinite(tolerance) || tolerance < 0)
    throw std::invalid_argument("negative or nonfinite tolerance");
  auto required = endpoints(track, gap);
  Indices kept{0};
  for (size_t i = 1; i < required.size(); ++i) {
    auto method = mode == Algorithm::greedy ? split : minimum;
    auto next = method(track, required[i - 1], required[i], metric, tolerance);
    kept.insert(kept.end(), next.begin(), next.end());
  }
  return kept;
}

struct Report {
  double spatial = 0, timed = 0;
  size_t gaps = 0;
};

inline Report audit(const Track &track, const Indices &kept, std::int64_t gap) {
  auto required = endpoints(track, gap);
  if (!std::is_sorted(kept.begin(), kept.end()) ||
      std::adjacent_find(kept.begin(), kept.end()) != kept.end() ||
      !std::includes(kept.begin(), kept.end(), required.begin(),
                     required.end()) ||
      kept.back() >= track.size())
    throw std::invalid_argument("lost required point or bad order");
  Report result;
  for (size_t i = 1; i < kept.size(); ++i) {
    auto a = kept[i - 1], b = kept[i];
    if (a + 1 == b && track[b].ms - track[a].ms > gap)
      ++result.gaps;
    for (size_t k = a + 1; k < b; ++k) {
      result.spatial = std::max(
          result.spatial, error(track[a], track[b], track[k], Metric::spatial));
      result.timed = std::max(
          result.timed, error(track[a], track[b], track[k], Metric::timed));
    }
  }
  return result;
}
} // namespace telemetry
