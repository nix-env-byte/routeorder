# RouteOrder

Find the shortest round trip through a small list of coordinates. I used dynamic programming to choose the visit order and exported the result as a GeoJSON line for map tools.

![Round trip optimizer example](preview.png)

## Build and test

CMake 3.16+, a C++17 compiler and Python 3.10+ for tests. Run these commands in the repository root on Linux.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

## Try it

Use fresh output paths for the following example.

```sh
build/routeorder < stops.txt > route.geojson
```

On seven sample stops the straight-line total drops from 29.70 km to 15.34 km. I checked the result against all 5,040 possible orders.

[Example output](sample/route.geojson) · [Tests](tests/test_project.py) · [Source](main.cpp)

## Input and output

Enter a unique label, latitude and longitude per row. The first point is the depot. Output contains the input distance, optimized distance, stop order and a LineString with longitude first.

## Scope

Great-circle distances use a spherical Earth with radius 6,371 km. The result is exact for this model, with no road network, traffic or time windows. The exponential search is capped at 16 destinations plus the depot.
