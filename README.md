# The stop that disappeared

The [crossing recording](crossing.csv) is a perfectly straight 18 m line. The cart waits at the midpoint for six seconds. A two-point polyline records the shape exactly, but during playback the cart keeps moving.

```sh
make demo
```

| Elapsed time | Recorded east | Spatial, 2 points | Timed, 4 points |
| ---: | ---: | ---: | ---: |
| 0 s | 0 m | 0 m | 0 m |
| 3 s | 9 m | 4.5 m | 9 m |
| 6 s | 9 m | 9 m | 9 m |
| 9 s | 9 m | 13.5 m | 9 m |
| 12 s | 18 m | 18 m | 18 m |

Both runs use a 0.1 m tolerance. **Spatial** measures distance to the closest point on the proposed segment. **Timed** compares each sample to the position at its own timestamp under linear interpolation. The second metric preserves this stop with two additional points.

## Compress a field survey

```sh
make
./polyline-thin optimal timed 0.6 2000 < survey.csv > compressed.csv
./polyline-thin greedy timed 0.6 2000 < survey.csv > quick.csv
```

The example keeps 6 of 24 samples in optimal mode and 8 in greedy mode. Both preserve the pinned sample at 2.1 s and leave the recording gap between 7.1 s and 11.8 s intact. The program checks every discarded position and reports both maximum errors on stderr.

Start with a numeric CSV headed `ms,east_m,north_m,pin`. Use strictly increasing nonnegative integer milliseconds, projected coordinates in metres and 1 for a required observation or 0 otherwise. Project raw geographic coordinates before compression.

The last argument is the largest permitted gap in **the original recording**. Longer intervals force both boundary samples to survive. The output adds a zero-based `segment` column. Never interpolate between segments. The remaining timestamps inside a segment can be far apart simply because valid observations were removed.

## Choosing an algorithm

[Greedy mode](telemetry.hpp) splits at the worst violation using a stack and costs O(n²) in the worst case. Optimal mode treats the original samples as vertices of an acyclic graph. A forward edge exists when every skipped sample satisfies the requested bound. A shortest path uses the fewest samples, with ties left to the scan order.

Optimal mode checks up to O(n³) distances with O(n) auxiliary memory. It accepts up to 1,200 samples per block between required endpoints. The error guarantee applies to recorded samples. Neither algorithm guarantees topology preservation or checks terrain between samples.

For plain geometry, [simplify.hpp](simplify.hpp) still provides `simplify(points, tolerance)`. Projection clamps to segment endpoints, so a reversal beyond the end cannot disappear merely because it lies on the same infinite line.

Build with a C++17 compiler supporting numeric `from_chars`. Run `make test` with Python 3.10+ for playback, bad input, pins, gaps and comparison with exhaustive subsets of 80 generated tracks under both metrics.
