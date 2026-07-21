# Movie Ticket Booking Service

A C++ backend service for booking online movie tickets. Supports concurrent requests with guaranteed no over-bookings.

## Features

- View all currently playing movies
- Browse theaters showing a selected movie
- View available seats for a screening (20 seats per theater)
- Book one or more seats atomically (all-or-nothing)
- Thread-safe: handles multiple simultaneous booking requests

## Prerequisites

- **CMake** 3.14 or later
- **C++20 compatible compiler:**
  - GCC 10+ (Linux)
  - Clang 14+ / Apple Clang 14+ (macOS)
  - MSVC 2019 16.10+ (Windows)
- **Git** (for fetching Google Test during build)
- **Internet connection** (first build only, to download Google Test)
- *(Optional)* **Doxygen** — for generating API documentation
- *(Optional)* **Docker** — for containerized builds

## Building

### Linux / macOS

```bash
mkdir build && cd build
cmake ..
make -j$(nproc 2>/dev/null || sysctl -n hw.ncpu)
```

### Windows (Visual Studio)

```cmd
mkdir build && cd build
cmake .. -G "Visual Studio 17 2022"
cmake --build . --config Release
```

### Windows (MinGW)

```cmd
mkdir build && cd build
cmake .. -G "MinGW Makefiles"
mingw32-make
```

## Running

After building, run the main executable:

```bash
# From the build directory
./ticket_booking
```

The CLI presents an interactive menu:
1. View all playing movies
2. Select a movie to see available theaters
3. Select a theater to see the seat map
4. Enter seat IDs (comma-separated) to book

Enter `0` at any movie selection prompt to exit.

## Running Tests

```bash
# From the build directory
ctest --output-on-failure
```

Or run the test binary directly for verbose output:

```bash
./tests/booking_tests
```

## Project Structure

```
├── CMakeLists.txt          Top-level build configuration
├── Dockerfile              Multi-stage Docker build
├── Doxyfile                Doxygen configuration
├── README.md               This file
├── include/
│   ├── models.h            Data structures (Movie, Theater, Screening, BookingResult)
│   ├── data_store.h        In-memory data store interface
│   └── booking_service.h   Public API for consumers
├── src/
│   ├── data_store.cpp      Data store implementation with sample data
│   ├── booking_service.cpp Service logic with concurrency control
│   └── main.cpp            CLI interface
└── tests/
    ├── CMakeLists.txt      Test build configuration
    └── booking_service_test.cpp  Unit tests
```

## API Overview

The primary consumer-facing interface is `BookingService` (defined in `include/booking_service.h`):

```cpp
class BookingService {
public:
    // Get all currently playing movies
    std::vector<Movie> getAllMovies() const;

    // Get theaters showing a specific movie
    std::vector<Theater> getTheatersForMovie(int movieId) const;

    // Get available (unbooked) seats for a movie/theater screening
    std::vector<std::string> getAvailableSeats(int movieId, int theaterId) const;

    // Book seats atomically - all succeed or all fail
    BookingResult bookSeats(int movieId, int theaterId,
                            const std::vector<std::string>& seatIds);
};
```

### Thread Safety

All methods on `BookingService` are safe for concurrent use. Booking operations acquire a per-screening mutex, so bookings to different movie/theater combinations proceed in parallel without contention.

### Booking Semantics

Bookings are **atomic**: if you request seats `[a1, a2, a3]` and `a2` is already booked, the entire request fails and no seats are reserved. This prevents partial bookings.

## Seat Layout

Each screening has 20 seats arranged in 5 rows (a-e) with 4 seats each (1-4):

```
        [ SCREEN ]
  a: [a1] [a2] [a3] [a4]
  b: [b1] [b2] [b3] [b4]
  c: [c1] [c2] [c3] [c4]
  d: [d1] [d2] [d3] [d4]
  e: [e1] [e2] [e3] [e4]
```

## Design Notes

- **No external database** — all data lives in memory for the lifetime of the process.
- **Per-screening locking** — fine-grained mutexes allow concurrent bookings across different screenings.
- **Separation of concerns** — `DataStore` handles data, `BookingService` handles logic and synchronization, `main.cpp` handles user interaction.
- **Extensibility** — the service layer can be wrapped with a REST/gRPC server, and `DataStore` can be swapped for a persistent backend without changing the public API.

## Docker

Build and run the application in a container (no local compiler needed):

```bash
# Build the image (compiles code and runs tests during build)
docker build -t ticket-booking .

# Run interactively
docker run -it ticket-booking
```

The Dockerfile uses a multi-stage build: GCC 13 for compilation and testing,
then copies just the binary into a minimal Debian runtime image.

## Generating Documentation

API documentation can be generated with Doxygen:

```bash
# Using the Doxyfile directly
doxygen Doxyfile

# Or via CMake
mkdir build && cd build
cmake .. -DBUILD_DOCS=ON
make docs
```

The generated HTML documentation will be in `docs/html/`. Open `docs/html/index.html`
in a browser to browse the API reference.

## Sample Session

```
╔══════════════════════════════════════╗
║   Movie Ticket Booking System        ║
╚══════════════════════════════════════╝

--- Now Playing ---
  1. The Dark Knight
  2. Inception
  3. Interstellar
  4. Oppenheimer
  5. Dune: Part Two
  0. Exit

Select a movie (number): 2

--- Theaters showing this movie ---
  1. IMAX Cinema Downtown
  3. Grand Screen Palace
  4. City Central Cinemas
  0. Back to movies

Select a theater (number): 1

  Available seats (20/20):
  ┌─────────────────────────┐
  │       [ SCREEN ]        │
  ├─────────────────────────┤
  │  a: [a1] [a2] [a3] [a4] │
  │  b: [b1] [b2] [b3] [b4] │
  │  c: [c1] [c2] [c3] [c4] │
  │  d: [d1] [d2] [d3] [d4] │
  │  e: [e1] [e2] [e3] [e4] │
  └─────────────────────────┘
  (XX = booked)

Enter seat(s) to book (comma-separated, e.g. a1,a2,b3): a1, a2, a3

✓ Successfully booked 3 seat(s): a1, a2, a3
```

## Reflection

**What aspect of this exercise did you find the most interesting?**

The concurrency piece was the most interesting part for me. When I first started thinking about it, the obvious move was to just slap a single global mutex around the booking logic and call it a day. But that felt wrong because it would mean that someone booking a seat for "Inception" at Theater 1 would block someone else booking for "Oppenheimer" at Theater 3, even though those are completely independent operations.

So I went with per-screening mutexes instead, where each movie-theater combination gets its own lock. That way, bookings to different screenings can happen in parallel without stepping on each other, and you only serialize when two requests are actually competing for seats in the same screening. The other thing I spent time on was making sure bookings are all-or-nothing. If you try to book seats `a1, a2, a3` and `a2` is already taken, I wanted the whole request to fail cleanly without leaving `a1` and `a3` in some half-booked state. Getting that right meant doing all the validation upfront before touching any state, which felt like the kind of detail that matters a lot in a real ticketing system.

**What did you find most cumbersome?**

Honestly, the CLI input handling. The actual backend logic was fun to write, but wiring up the interactive terminal interface felt like a chore. You have to manually deal with `std::cin` getting into a bad state when someone types a letter instead of a number, clear the input buffer, handle edge cases like empty input or extra whitespace in comma-separated seat lists. None of this is hard, but it takes a surprising amount of boilerplate code.