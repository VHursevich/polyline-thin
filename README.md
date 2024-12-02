# Polyline thinning

Pass projected points to `simplify(points, tolerance)`. For example, a 0.3 metre wiggle disappears at a tolerance of half a metre.

```cpp
#include "simplify.hpp"
auto line = simplify({{0,0},{1,.3},{2,0},{2,3}}, .5);
```

Distances use the nearest point on a **segment**. Projecting on an infinite line would erase a reversal past the end of a track. The implementation uses a stack of index pairs and keeps original point order. Worst-case time is quadratic. Project longitude and latitude before using a tolerance in metres.

```sh
g++ -std=c++17 -Wall -Wextra -pedantic test.cpp -o check && ./check
```
