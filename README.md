# PathFinder

An interactive C++17 route planner for Dwarka, Delhi. Select two points on the map to find a route or compare BFS, Dijkstra and A* on the same road network.

![PathFinder map with source and destination selected in Dwarka](docs/pathfinder.webp)

## What changes when you switch algorithms?

BFS minimizes the number of road segments. Dijkstra minimizes distance in metres. A* uses the Haversine distance to the destination to prioritize promising paths.

In one comparison, BFS took 57 segments over 8.93 km. Dijkstra and A* both took 79 segments over 6.47 km. Taking more segments saved **2.46 km**.

## Local benchmark

The benchmark ran 500 queries on a Release build. Four destinations were unreachable from their respective sources. A* matched Dijkstra's distance on all 496 reachable routes and explored **75.17% fewer nodes** on average.

| Algorithm | Mean (ms) | Median (ms) | P95 (ms) | P99 (ms) | Mean nodes explored | Mean distance |
|---|---:|---:|---:|---:|---:|---:|
| BFS | 5.397 | 3.825 | 15.196 | 28.390 | 10,469 | 9.22 km |
| Dijkstra | 6.209 | 4.578 | 18.556 | 24.466 | 10,632 | 5.91 km |
| A* | 2.307 | 1.379 | 7.104 | 14.636 | 2,640 | 5.91 km |

The table covers reachable queries. Dividing Dijkstra's mean time by the A* mean gives a **2.69× speedup** for this run. Timings cover route search and path reconstruction. Graph loading, map rendering and HTTP latency are excluded. Hardware and map updates can change the results.

## Run locally on Windows

Use PowerShell with Git, Python 3.12, CMake, Ninja and the MSYS2 UCRT64 C++ compiler installed. Adjust the compiler path if MSYS2 is installed elsewhere. If Conda is active, run `conda deactivate` first to avoid conflicting DLLs.

### 1. Prepare the road data

```powershell
git clone https://github.com/AayushSaini16/PathFinder.git
Set-Location PathFinder
python -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r scripts/requirements.txt
.\.venv\Scripts\python.exe scripts/download_network.py
.\.venv\Scripts\python.exe scripts/export_network.py
```

The download requires internet access. Keep the generated nodes, edges and geometry CSVs together because their IDs must refer to the same export.

### 2. Build and start the server

Run these commands from the repository root.

```powershell
$env:Path = "C:\msys64\ucrt64\bin;$env:Path"
cmake -S backend -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=C:/msys64/ucrt64/bin/g++.exe
cmake --build build
.\build\pathfinder_server.exe
```

Open [PathFinder](http://127.0.0.1:8080/app/). Click two points near roads in Dwarka, select an algorithm and choose **Find Route**. Choose **Compare Algorithms** to see all three results. The map needs internet access for tiles. Press Ctrl+C in the terminal to stop the server.

## How routing works

1. Python and OSMnx export OpenStreetMap roads. The benchmark snapshot contained 21,694 nodes, 59,905 directed edges and 166,314 geometry points.
2. C++ loads a weighted directed multigraph. Adjacency lists preserve one-way roads and parallel edges. Node IDs use 64-bit integers.
3. The map snaps each selection to a nearby graph node. The server runs the selected search and reconstructs the route from predecessor edges.
4. Each edge ID identifies a specific road geometry. Leaflet draws those coordinates so curves and parallel roads appear correctly.

## API examples

Send JSON to `POST /api/v1/route`. The algorithm values are `bfs`, `dijkstra` and `astar`.

```json
{"source":249824218,"destination":249824242,"algorithm":"astar"}
```

On the original snapshot this returned 504.21 metres, two road segments and seven geometry points. IDs may change after a fresh download.

Send the same pair to `POST /api/v1/compare` to obtain all three routes and comparison metrics.

```json
{"source":249824218,"destination":249824242}
```

## Reproduce the benchmark

From the project root, the following command writes a new `benchmarks/results.csv` and replaces any previous run.

```powershell
.\build\benchmark.exe
```

## Scope and attribution

PathFinder is a local algorithm comparison tool for a bounded road network. It does not account for live traffic or turn restrictions. A route outside the downloaded region may be shorter.

Road data and map © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright).
