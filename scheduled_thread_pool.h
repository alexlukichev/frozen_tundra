// Copyright (c) 2026 Alexander Lukichev
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in
// all copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.

#ifndef __FROZEN_TUNDRA_SCHEDULED_THREAD_POOL
#define __FROZEN_TUNDRA_SCHEDULED_THREAD_POOL

#include <chrono>
#include <functional>
#include <map>
#include <thread>
#include <vector>

namespace frozen_tundra {

// A thread pool that executes tasks at a specific time.
//
// ScheduledThreadPool allows you to schedule tasks for future execution.
// It uses a set of worker threads to process tasks as their scheduled time
// arrives.
//
// Clk: The C++ clock type to use (e.g., std::chrono::steady_clock).
template <typename Clk> class ScheduledThreadPool {
public:
  using Clock = Clk;
  using TimePoint = std::chrono::time_point<Clock>;

  // Context passed to each task during execution.
  struct Context {
    TimePoint at; // The time at which the task was scheduled to run.
  };

  // The task type, a function that takes a Context reference.
  using Task = std::function<void(const Context&)>;

  // Constructs a ScheduledThreadPool with a fixed number of threads.
  //
  // nthreads: The number of worker threads to spawn.
  explicit ScheduledThreadPool(int nthreads) : stop_{false} {
    threads_.reserve(nthreads);
    for (int i = 0; i < nthreads; ++i) {
      threads_.push_back(std::thread([this]() {
        while (!this->stop_) {
          TimePoint peek;
          Task task;
          {
            std::unique_lock<std::mutex> lock{this->mu_};
            TimePoint wake_up_at = this->Peek();
            this->cv_.wait_until(lock, wake_up_at, [this, wake_up_at]() {
              return this->stop_ || this->Peek() <= Clock::now() ||
                     this->Peek() < wake_up_at;
            });
            if (this->stop_) {
              return;
            }
            if (this->queue_.empty()) {
              continue;
            }
            peek = this->Peek();
            if (peek <= Clock::now()) {
              task = std::move(this->queue_.begin()->second);
              this->queue_.erase(this->queue_.begin());
            } else {
              continue;
            }
          }
          task(Context{.at = peek});
        }
      }));
    }
  }

  // Destructor. Stops and joins all worker threads.
  ~ScheduledThreadPool() {
    Stop();
    Join();
  }

  // Schedules a task for execution at a specific time.
  //
  // at: The time point when the task should be executed.
  // task: The task to be executed.
  void Schedule(TimePoint at, Task&& task) {
    {
      std::unique_lock<std::mutex> lock{mu_};
      queue_.insert(std::make_pair(at, std::move(task)));
    }
    cv_.notify_all();
  }

  // Signals all worker threads to stop.
  //
  // New tasks will not be executed after this call.
  void Stop() {
    stop_ = true;
    cv_.notify_all();
  }

  // Waits for all worker threads to finish and exit.
  void Join() {
    for (std::thread& t : threads_) {
      t.join();
    }
  }

private:
  using QueueElement = std::pair<TimePoint, Task>;

  std::multimap<TimePoint, Task> queue_;
  std::mutex mu_;
  std::condition_variable cv_;

  bool stop_;
  std::vector<std::thread> threads_;

  // Must be guarded by the lock
  TimePoint Peek() {
    if (queue_.empty()) {
      return TimePoint::max();
    }
    return queue_.cbegin()->first;
  }
};

} // namespace frozen_tundra

#endif