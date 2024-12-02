#include "simplify.hpp"
#include <cassert>
int main() {
  assert(simplify({}, 0).empty());
  assert(simplify({{0, 0}, {1, .3}, {2, 0}, {2, 3}}, .5).size() == 3);
  assert(simplify({{0, 0}, {3, 0}, {2, 0}}, .1).size() == 3);
  assert(simplify({{0, 0}, {1, 0}, {0, 0}}, .9).size() == 3);
  assert(simplify({{0, 0}, {0, 0}, {0, 0}}, 0).size() == 2);
}
