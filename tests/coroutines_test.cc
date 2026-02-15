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

#include "coroutines.h"
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <vector>

#include "gtest/gtest.h"

namespace {

using frozen_tundra::TwoInABox;

struct MyData {
  int v;
};

class TestCoroutines : public TwoInABox<MyData> {
public:
  TestCoroutines(int max_count)
      : TwoInABox{std::chrono::milliseconds(10), std::chrono::milliseconds(10)},
        max_count_(max_count), produced_count_(0) {}

  bool Produce(MyData &data) override {
    if (produced_count_ >= max_count_) {
      return false;
    }
    data.v = produced_count_++;
    return true;
  }

  void Consume(const MyData &data) override {
    std::lock_guard<std::mutex> lock(mu_);
    consumed_values_.push_back(data.v);
    if (consumed_values_.size() >= static_cast<size_t>(max_count_)) {
      cv_.notify_all();
    }
  }

  void WaitUntilDone() {
    std::unique_lock<std::mutex> lock(mu_);
    cv_.wait_for(lock, std::chrono::seconds(5), [this]() {
      return consumed_values_.size() >= static_cast<size_t>(max_count_);
    });
  }

  const std::vector<int> &GetConsumedValues() const { return consumed_values_; }

private:
  int max_count_;
  int produced_count_;
  std::vector<int> consumed_values_;
  std::mutex mu_;
  std::condition_variable cv_;
};

TEST(CoroutinesTest, SequentialProductionAndConsumption) {
  const int kCount = 10;
  TestCoroutines test(kCount);

  test.Start();
  test.WaitUntilDone();
  test.Stop();
  test.Join();

  const auto &consumed = test.GetConsumedValues();
  ASSERT_EQ(consumed.size(), kCount);
  for (int i = 0; i < kCount; ++i) {
    EXPECT_EQ(consumed[i], i);
  }
}

TEST(CoroutinesTest, EmptyProduction) {
  TestCoroutines test(0);

  test.Start();
  std::this_thread::sleep_for(std::chrono::milliseconds(50));
  test.Stop();
  test.Join();

  EXPECT_TRUE(test.GetConsumedValues().empty());
}

} // namespace