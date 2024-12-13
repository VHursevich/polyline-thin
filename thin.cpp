#include "telemetry.hpp"
#include <charconv>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <string_view>

using namespace telemetry;
Track read(std::istream &input) {
  Track t;
  std::string line;
  if (!std::getline(input, line) ||
      (line != "ms,east_m,north_m,pin" && line != "ms,east_m,north_m,pin\r"))
    throw std::invalid_argument("expected ms,east_m,north_m,pin");
  while (std::getline(input, line)) {
    std::istringstream parser(line);
    char a, b, c;
    Fix s{};
    int pin;
    std::string extra;
    if (!(parser >> s.ms >> a >> s.p.x >> b >> s.p.y >> c >> pin) || a != ',' ||
        b != ',' || c != ',' || (pin != 0 && pin != 1) || parser >> extra)
      throw std::invalid_argument("invalid sample on line " +
                                  std::to_string(t.size() + 2));
    s.pin = pin;
    t.push_back(s);
  }
  return t;
}

template <class T> T number(std::string_view s) {
  T value{};
  auto result = std::from_chars(s.data(), s.data() + s.size(), value);
  if (result.ec != std::errc{} || result.ptr != s.data() + s.size())
    throw std::invalid_argument("expected a number");
  return value;
}

int main(int argc, char **argv) {
  try {
    if (argc != 5)
      throw std::invalid_argument(
          "polyline-thin greedy|optimal spatial|timed tolerance_m gap_ms");
    std::string mode = argv[1], kind = argv[2];
    if ((mode != "greedy" && mode != "optimal") ||
        (kind != "timed" && kind != "spatial"))
      throw std::invalid_argument("unknown mode or metric");
    auto tolerance = number<double>(argv[3]);
    auto gap = number<std::int64_t>(argv[4]);
    auto metric = kind == "timed" ? Metric::timed : Metric::spatial;
    auto rows = read(std::cin);
    auto kept =
        encode(rows, metric, tolerance, gap,
               mode == "greedy" ? Algorithm::greedy : Algorithm::optimal);
    auto result = audit(rows, kept, gap);
    if ((metric == Metric::timed ? result.timed : result.spatial) > tolerance)
      throw std::logic_error("bound check failed");
    std::cerr << std::setprecision(8) << "kept " << kept.size() << '/'
              << rows.size() << "   gaps " << result.gaps << "   max spatial "
              << result.spatial << " m   max timed " << result.timed << " m\n";
    std::cout << "segment,ms,east_m,north_m,pin\n" << std::setprecision(17);
    size_t segment = 0;
    for (auto k : kept) {
      auto row = rows[k];
      if (k && row.ms - rows[k - 1].ms > gap)
        ++segment;
      std::cout << segment << "," << row.ms << ',' << row.p.x << ',' << row.p.y
                << ',' << row.pin << '\n';
    }
    return std::cout ? 0 : 1;
  } catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 2;
  }
}
