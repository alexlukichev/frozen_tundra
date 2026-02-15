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

#include "scheduled_thread_pool.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <mutex>
#include <vector>

#include "gtest/gtest.h"

namespace {

using frozen_tundra::ScheduledThreadPool;
using Clock = std::chrono::steady_clock;
using STP = ScheduledThreadPool<Clock>;

TEST(ScheduledThreadPoolTest, SchedulesTaskInFuture) {
  STP pool(2);
  std::atomic<bool> executed{false};
  auto now = Clock::now();
  auto delay = std::chrono::milliseconds(100);

  pool.Schedule(now + delay, [&](const STP::Context &ctx) {
    executed = true;
    EXPECT_GE(Clock::now(), now + delay);
  });

  std::this_thread::sleep_for(delay * 2);
  EXPECT_TRUE(executed);
}

TEST(ScheduledThreadPoolTest, MaintainsOrder) {
  STP pool(1); // Single thread to ensure strict ordering if possible, though
               // Schedule logic handles it
  std::vector<int> results;
  std::mutex mu;
  auto now = Clock::now();

  pool.Schedule(now + std::chrono::milliseconds(200),
                [&](const STP::Context &) {
                  std::lock_guard<std::mutex> lock(mu);
                  results.push_back(200);
                });

  pool.Schedule(now + std::chrono::milliseconds(100),
                [&](const STP::Context &) {
                  std::lock_guard<std::mutex> lock(mu);
                  results.push_back(100);
                });

  pool.Schedule(now + std::chrono::milliseconds(300),
                [&](const STP::Context &) {
                  std::lock_guard<std::mutex> lock(mu);
                  results.push_back(300);
                });

  std::this_thread::sleep_for(std::chrono::milliseconds(500));

  std::lock_guard<std::mutex> lock(mu);
  ASSERT_EQ(results.size(), 3);
  EXPECT_EQ(results[0], 100);
  EXPECT_EQ(results[1], 200);
  EXPECT_EQ(results[2], 300);
}

TEST(ScheduledThreadPoolTest, ImmediateTask) {
  STP pool(2);
  std::atomic<int> count{0};

  pool.Schedule(Clock::now(), [&](const STP::Context &) { count++; });

  std::this_thread::sleep_for(std::chrono::milliseconds(50));
  EXPECT_EQ(count, 1);
}

TEST(ScheduledThreadPoolTest, StressTest) {
  STP pool(4);
  const int kNumTasks = 100;
  std::atomic<int> completed{0};
  auto now = Clock::now();

  for (int i = 0; i < kNumTasks; ++i) {
    pool.Schedule(now + std::chrono::milliseconds(i),
                  [&](const STP::Context &) { completed++; });
  }

  std::this_thread::sleep_for(std::chrono::milliseconds(kNumTasks + 200));
  EXPECT_EQ(completed, kNumTasks);
}

TEST(ScheduledThreadPoolTest, SimultaneousTasks) {
  STP pool(4);
  const int kNumTasks = 20;
  std::atomic<int> completed{0};
  auto target_time = Clock::now() + std::chrono::milliseconds(100);

  for (int i = 0; i < kNumTasks; ++i) {
    pool.Schedule(target_time, [&](const STP::Context &) { completed++; });
  }

  std::this_thread::sleep_for(std::chrono::milliseconds(200));
  EXPECT_EQ(completed, kNumTasks);
}

TEST(ScheduledThreadPoolTest, DestructionWithPendingTasks) {
  std::atomic<int> completed{0};
  {
    STP pool(2);
    pool.Schedule(Clock::now() + std::chrono::seconds(10),
                  [&](const STP::Context &) { completed++; });
  } // pool goes out of scope and should stop/join immediately without executing
    // the 10s task
  EXPECT_EQ(completed, 0);
}

} // namespace