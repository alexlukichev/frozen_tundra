# Frozen Tundra

A lightweight, header-only C++ library providing utilities for concurrent programming.

## Features

### Scheduled Thread Pool
`ScheduledThreadPool` allows you to schedule tasks for execution at specific future points in time.

### Coroutines
`TwoInABox` implements a pipeline for processing data in a streaming fashion. It uses two slots for data buffering, allowing the producer and consumer to work in parallel.

## Installation & Usage

Frozen Tundra is a header-only library.

### CMake Integration

The following library entries are defined:
* `frozen_tundra::coroutines` -- Coroutines library
* `frozen_tundra::scheduled_thread_pool` -- Scheduled Thread Pool library

### Usage Examples

#### Scheduled Thread Pool
```cpp
using Clock = std::chrono::steady_clock;
frozen_tundra::ScheduledThreadPool<Clock> pool(4); // 4 worker threads

auto now = Clock::now();
pool.Schedule(now + std::chrono::seconds(2), [](const auto& ctx) {
    std::cout << "Scheduled at" << ctx.at << std::endl;
});
```

#### TwoInABox
```cpp
struct MyData { 
  // Some data to process.
};

class MyProcessor : public frozen_tundra::TwoInABox<MyData> {
public:
    MyProcessor() : TwoInABox(
      std::chrono::seconds(10), std::chrono::seconds(10)) {}

protected:
    bool Produce(MyData& data) override {
        // Long running producer operation.
        return true; // No failure
    }

    void Consume(const MyData& data) override {
        // Long running consumer operation.
    }
};

// Usage:
MyProcessor proc;
proc.Start();
// ...
proc.Stop();
proc.Join();
```

## Building Tests

To build and run the included unit tests:

```bash
mkdir build && cd build
cmake ..
make
ctest
```

## License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

(c) 2026 Alexander Lukichev
