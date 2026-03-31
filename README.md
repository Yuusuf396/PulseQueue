# PulseQueue

PulseQueue is a C++17 multithreaded job queue with priority scheduling, delayed jobs,
thread-safe logging, retry handling, and flat-file persistence.

## Build

```bash
cmake -S . -B build
cmake --build build
```

## Run

```bash
./build/PulseQueue
```

## CLI

- `status` prints queue depth and DONE/FAILED counts
- `pause` blocks workers from taking new jobs
- `resume` lets workers consume jobs again
- `quit` stops the scheduler, drains the queue, and exits cleanly
