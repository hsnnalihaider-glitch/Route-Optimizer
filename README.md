# Route Optimizer

A C++17 and SFML delivery simulator for 11 Pakistani cities connected by 15 roads. Create a delivery, assign the closest available rider, and watch the rider travel to the pickup city and follow the shortest route to the destination.

The map uses fixed, approximate distances. All orders and rider locations stay in memory for the current session.

## Try a delivery

1. Press **N**, then click **Hyderabad** and **Multan** on the map.
2. Press **A**. Ali Raza starts in Karachi, 165 km from the pickup. His marker turns red as he heads to Hyderabad.
3. At pickup, the order changes from **Assigned** to **Transit**. The gold route runs from Hyderabad through Sukkur to Multan. Its 715 km total excludes the pickup trip.
4. Press **D** to confirm delivery and release the rider in Multan. You can also press **D** early to finish an active trip immediately.

## Build and run

Use a C++17 compiler and **SFML 2.5 or 2.6**. The application uses the SFML 2 API. The interface looks for a system font or a local TrueType font at `fonts/arial.ttf`.

### Linux

On Debian or Ubuntu with SFML 2.x packages available, run

```sh
sudo apt install build-essential libsfml-dev fonts-dejavu-core
make
./RouteOptimizer
```

### Windows with MinGW

Install the [SFML 2.6.2 package](https://www.sfml-dev.org/download/sfml/2.6.2/) matching your MinGW compiler and architecture. Extract it so that `C:\SFML\include` and `C:\SFML\lib` exist. From the project directory, run

```bat
g++ -std=c++17 -O2 main.cpp -o RouteOptimizer.exe -IC:\SFML\include -LC:\SFML\lib -lsfml-graphics -lsfml-window -lsfml-system
```

Copy `sfml-graphics-2.dll`, `sfml-window-2.dll`, and `sfml-system-2.dll` from the matching SFML package's `bin` directory beside the executable. Keep MinGW's `bin` directory on your PATH and launch `RouteOptimizer.exe`.

### macOS

With SFML 2.x installed, pass its installation prefix to Make.

```sh
make SFML_DIR=/path/to/sfml-2
./RouteOptimizer
```

## Controls

| Input | Action |
| --- | --- |
| N | Start an order, then click two different cities |
| A | Assign the nearest free rider to the oldest pending order |
| D | Complete the selected active delivery, or the first active one if nothing is selected |
| Click an order | Select it and highlight its delivery route |
| C | Clear the selection and route |
| Scroll or ↑ / ↓ | Browse orders |
| B / F | Run breadth-first or depth-first traversal from Karachi |
| Esc | Cancel city selection, or exit when idle |

## Algorithms and data structures

- **Dijkstra** uses a custom binary min-heap on a weighted, undirected graph. The dispatcher compares shortest pickup distances for all available riders. The first rider in the list wins a tie.
- **BFS** uses a linked-list queue. **DFS** explores recursively and detects cycles. Both take O(V + E) time.
- **Rider lookup** uses a hash table with separate chaining. **Order storage** uses a dynamic array that doubles its capacity as it grows.

The graph and map are in `Graph.h`, custom containers in `DSA.h`, and shared types in `Types.h`. The order and rider logic lives in `App.h`. The graphical interface uses `GUI.h` and `OrderList.h`, with `main.cpp` as the entry point.

## Tests

Run `make test` with a C++17 compiler. No SFML installation or display is required. The suite checks all 121 city pairs against Floyd–Warshall, invalid and disconnected graphs, rider movement, order completion, scrolling, selection and container growth.
