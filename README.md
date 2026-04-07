# pthread-train-simulation

A multithreaded train passenger simulation written in C using POSIX threads (`pthread`).

## Overview

This program simulates two trains transporting passengers across 5 stations. Each train runs as an independent thread, and **mutex locks** prevent two trains from occupying the same station at the same time, ensuring thread-safe access to shared station state.

## System Design

| Component | Details |
|---|---|
| Trains | 2 trains (Train 0: capacity 100, Train 1: capacity 50) |
| Stations | 5 stations (Station 0-4) |
| Initial passengers at Station 0 | 500 (waiting to be picked up) |
| Passengers to drop off | Station 1: 50, Station 2: 100, Station 3: 250, Station 4: 100 |

### How It Works

- **Station 0** is the origin -- trains load passengers here and return here when empty.
- **Stations 1-4** are destinations -- trains unload passengers at these stops.
- Trains move forward through stations as long as they carry passengers, then return to Station 0 to pick up more.
- The simulation ends when all passengers have been delivered and both trains return empty to Station 0.

### Synchronization

- Each station has its own `pthread_mutex_t` to ensure only one train visits at a time.
- A shared `stdout_mutex` serializes console output so print statements from different threads don't interleave.

## Files

```
Assignment-5/
-- assignment-5.c   # Main source file
-- typescript       # Sample program output / terminal recording
```

## Build & Run

**Requirements:** GCC and pthreads (standard on Linux/macOS)

```bash
# Compile
gcc -o asg5 assignment-5.c -lpthread

# Run
./asg5
```

## Sample Output

```
Train 0 ENTERS Station 0
    Station 0 has 500 passengers left to pick up
    Train 0 is at Station 0 and has 0/100 passengers
        Loading passengers...
    Train 0 is at Station 0 and has 100/100 passengers
    Station 0 has 400 passengers left to pick up
Train 0 LEAVES Station 0
Train 1 ENTERS Station 0
    ...
```

## Concepts Demonstrated

- POSIX thread creation and joining (`pthread_create`, `pthread_join`)
- Mutual exclusion with `pthread_mutex_t`
- Shared memory access between threads
- Producer-consumer style resource management
