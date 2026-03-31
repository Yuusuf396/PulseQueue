# ⚡ PulseQueue Lite — Project Plan
> Minimal multithreaded job queue in C++17 | 1-day build | Interview-ready

---

## 📁 Project Structure

```
PulseQueue/
├── CMakeLists.txt
├── README.md
├── include/
│   ├── Job.h
│   ├── JobQueue.h
│   └── ThreadPool.h
└── src/
    ├── main.cpp
    ├── JobQueue.cpp
    └── ThreadPool.cpp
```

---

## 🏗️ Architecture Overview

```
main()
 ├── Job          → id (int) + type (string)
 ├── JobQueue     → thread-safe queue (mutex + condition_variable)
 │    ├── push()  → enqueue a job
 │    └── pop()   → dequeue (blocks if empty)
 └── ThreadPool   → manages 3 worker threads
      └── Worker  → loop: pop → process → log → repeat
```

### Data Flow

```
main thread
  │
  ├─ pushes 10 jobs ──────────────────────────────────────┐
  │                                                        ▼
  │                                               [ JobQueue (mutex) ]
  │                                                        │
  ├─ Worker 1 ◄──────────────────────── pop() + process() ┤
  ├─ Worker 2 ◄──────────────────────── pop() + process() ┤
  └─ Worker 3 ◄──────────────────────── pop() + process() ┘
```

---

## 🧩 Component Breakdown

### 1. `Job` — Data Structure
**File:** `include/Job.h`

| Field  | Type     | Description              |
|--------|----------|--------------------------|
| `id`   | `int`    | Unique job identifier    |
| `type` | `string` | Job label (e.g. "EMAIL") |

```cpp
struct Job {
    int id;
    std::string type;
};
```

---

### 2. `JobQueue` — Thread-Safe Queue
**Files:** `include/JobQueue.h` / `src/JobQueue.cpp`

**State:**
```cpp
std::queue<Job>           queue_;
std::mutex                mtx_;
std::condition_variable   cv_;
bool                      done_ = false;
```

**Interface:**

| Method        | Behaviour                                                    |
|---------------|--------------------------------------------------------------|
| `push(job)`   | Lock → enqueue → notify one waiting thread                   |
| `pop(job&)`   | Lock → wait if empty (or done) → dequeue → return true/false |
| `shutdown()`  | Set `done_ = true` → `notify_all()` to wake all workers      |

**`pop()` logic (critical section):**
```cpp
bool pop(Job& job) {
    std::unique_lock<std::mutex> lock(mtx_);
    cv_.wait(lock, [&]{ return !queue_.empty() || done_; });
    if (queue_.empty()) return false;   // shutdown path
    job = queue_.front();
    queue_.pop();
    return true;
}
```

> ✅ This avoids busy-waiting — the thread sleeps until notified.

---

### 3. `ThreadPool` — Worker Management
**Files:** `include/ThreadPool.h` / `src/ThreadPool.cpp`

**State:**
```cpp
std::vector<std::thread> workers_;
JobQueue&                queue_;
```

**Worker loop:**
```cpp
void workerLoop(int workerId) {
    Job job;
    while (queue_.pop(job)) {
        std::cout << "Worker " << workerId
                  << " processing job " << job.id
                  << " [" << job.type << "]\n";

        // Simulate work
        std::this_thread::sleep_for(
            std::chrono::milliseconds(300 + rand() % 400)
        );
    }
}
```

**Lifecycle:**

```
ThreadPool::start()  → spawn N threads, each runs workerLoop()
ThreadPool::stop()   → queue_.shutdown() → join all threads
```

---

### 4. `main.cpp` — Entry Point

```cpp
int main() {
    JobQueue queue;
    ThreadPool pool(queue, 3);   // 3 workers

    pool.start();

    // Push 10 jobs
    std::vector<std::string> types = {"EMAIL", "REPORT", "NOTIFY", "EXPORT", "SYNC"};
    for (int i = 1; i <= 10; i++) {
        queue.push({ i, types[i % types.size()] });
    }

    // Wait then shut down cleanly
    std::this_thread::sleep_for(std::chrono::seconds(6));
    pool.stop();

    std::cout << "All jobs processed. Shutting down.\n";
    return 0;
}
```

---

## ⏱️ Hour-by-Hour Build Plan

### Hour 1 — Setup + `Job` struct
- [ ] Create project folders and `CMakeLists.txt`
- [ ] Write `Job.h` with `id` and `type`
- [ ] Write a stub `main.cpp` that creates a few jobs and prints them
- [ ] Verify it compiles clean

**Goal:** Compiles and prints job data.

---

### Hour 2 — Thread-Safe `JobQueue`
- [ ] Write `JobQueue.h` with `push()`, `pop()`, `shutdown()`
- [ ] Implement the `condition_variable` wait logic in `pop()`
- [ ] Test single-threaded: push 5 jobs, pop them in a loop
- [ ] Confirm no data races with basic sanity check

**Goal:** Queue works correctly without concurrency yet.

---

### Hour 3 — Worker Threads via `ThreadPool`
- [ ] Write `ThreadPool.h/.cpp` with `start()` and `stop()`
- [ ] Each worker runs `workerLoop(id)` in its own `std::thread`
- [ ] Hook workers into `JobQueue`
- [ ] Push jobs from main, verify workers pick them up

**Goal:** See `Worker X processing job Y` logs in terminal.

---

### Hour 4 — Simulated Work + Logging
- [ ] Add `sleep_for(300–700ms)` in worker loop
- [ ] Add random delay with `rand() % 400`
- [ ] Polish log output format:
  ```
  [Worker 2] Job 7 (EXPORT) started
  [Worker 2] Job 7 (EXPORT) done in 412ms
  ```
- [ ] (Optional) Add job retry counter to `Job` struct

**Goal:** Realistic async output, readable logs.

---

### Hour 5 — Clean Shutdown
- [ ] Verify `shutdown()` calls `notify_all()` correctly
- [ ] Confirm all threads are `join()`-ed in `stop()`
- [ ] Test edge cases: shutdown before all jobs done, empty queue shutdown
- [ ] Final cleanup: remove debug prints, tidy includes

**Goal:** Program exits cleanly with no hanging threads.

---

## 📋 `CMakeLists.txt` Template

```cmake
cmake_minimum_required(VERSION 3.14)
project(PulseQueue)

set(CMAKE_CXX_STANDARD 17)

add_executable(pulsequeue
    src/main.cpp
    src/JobQueue.cpp
    src/ThreadPool.cpp
)

target_include_directories(pulsequeue PRIVATE include)

find_package(Threads REQUIRED)
target_link_libraries(pulsequeue Threads::Threads)
```

Build & run:
```bash
mkdir build && cd build
cmake ..
make
./pulsequeue
```

---

## ✅ Expected Output (Sample)

```
[Worker 1] Job 1 (EMAIL)  → started
[Worker 2] Job 2 (REPORT) → started
[Worker 3] Job 3 (NOTIFY) → started
[Worker 1] Job 1 (EMAIL)  → done
[Worker 1] Job 4 (EXPORT) → started
[Worker 3] Job 3 (NOTIFY) → done
[Worker 3] Job 5 (SYNC)   → started
...
All jobs processed. Shutting down.
```

---

## 🔒 Concurrency Rules (Don't Break These)

| Rule | Why |
|------|-----|
| Always lock before touching `queue_` | Prevents data races |
| Use `cv_.wait()` not a spin loop | Avoids wasting CPU |
| Call `notify_all()` on shutdown | Wakes every blocked thread |
| `join()` every thread | Prevents crash on exit |
| Check `done_` inside the predicate | Handles spurious wakeups |

---

## 🔁 Optional: Basic Retry Logic

Add to `Job` struct:
```cpp
int retries = 0;
static const int MAX_RETRIES = 3;
```

In worker loop:
```cpp
if (jobFailed && job.retries < Job::MAX_RETRIES) {
    job.retries++;
    queue_.push(job);   // re-enqueue
}
```

---

## 🎤 Interview Talking Points

| Question | Your Answer |
|----------|-------------|
| Why `condition_variable`? | Avoids busy-waiting; thread sleeps until data arrives |
| How do you shut down? | Set `done_ = true`, call `notify_all()`, then `join()` all threads |
| How do you prevent data races? | Every queue access is inside a `std::unique_lock` |
| What's a spurious wakeup? | `cv_.wait()` can wake early; the lambda predicate re-checks the condition |
| Could this deadlock? | Only if `notify_all()` is never called — `shutdown()` guarantees it |
| How would you scale this? | Tune thread count, add priority queue, or use lock-free structures |

---

## 🧾 Resume Bullet Points

**PulseQueue Lite — Multithreaded Job Processing System** | C++17

- Built a multithreaded C++ job queue using `std::mutex` and `std::condition_variable` to coordinate concurrent worker threads across a producer-consumer pipeline.
- Implemented thread-safe `push()` and blocking `pop()` with predicate-guarded waits to eliminate busy-waiting and handle spurious wakeups correctly.
- Designed graceful shutdown using a shared `done_` flag and `notify_all()` to unblock all waiting workers, followed by deterministic `join()` of all threads.
- Simulated async task processing with randomized delays and structured logging to demonstrate real-world concurrency behavior.

---

## 🏁 Definition of Done

- [ ] `./pulsequeue` runs without errors
- [ ] All 10 jobs are processed and logged
- [ ] No thread is left hanging after exit
- [ ] Code is readable, no over-engineering
- [ ] You can explain every line in an interview