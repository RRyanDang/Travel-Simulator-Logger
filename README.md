# Travel Simulator Assignment

This repository contains a C++ travel simulator project with logging support.

The simulator models a vehicle journey over time, demonstrating an object-oriented approach with state updates and event logging; it’s intended as a small learning exercise in simulation loops, modular design, and basic telemetry.

The logging subsystem is implemented as a low-level, non-blocking UDP data sink that sends timestamped log records to a local log server from a dedicated receiver thread.

It provides a severity-based filter (DEBUG, WARNING, ERROR, CRITICAL) so the logger can be treated as a lightweight telemetry channel for QA and test automation: enable debug verbosity when investigating failures, then keep only high-severity events in regular runs to spot system flaws, runtime invariants, and edge-case behaviors.

Because the log level can be adjusted at runtime, this setup supports on-the-fly visibility tuning for regression testing, fault diagnosis, and understanding how the simulated system behaves under different conditions.

## 📁 Project Files

- `TravelSimulator.cpp` - Main program entry point for running the simulator.
- `Automobile.cpp` / `Automobile.h` - Automobile representation used by the simulator.
- `Logger.cpp` / `Logger.h` - Logging utility to record simulator events.
- `LogServer.cpp` - (Optional) Log server implementation for managing logs.
- `Makefile` - Build instructions for compiling the project.

## ✅ Build Instructions

1. Open a command prompt or PowerShell in this folder.
2. Run:

```sh
make
```

This should compile the project and create an executable (e.g., `TravelSimulator.exe`).

## ▶️ Run

From the same folder, run:

```sh
./TravelSimulator
```

## 🛠️ Notes

- If you have issues building, ensure you have a working C++ compiler (e.g., MSVC, MinGW) and `make` installed.
- The simulator and logger behavior is defined in the `.cpp` and `.h` files; feel free to explore and modify.
