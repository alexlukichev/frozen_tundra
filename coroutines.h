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

#ifndef __FROZEN_TUNDRA_COROUTINES
#define __FROZEN_TUNDRA_COROUTINES

#include <array>
#include <chrono>
#include <optional>
#include <thread>

namespace frozen_tundra {

// A class that implements a producer-consumer pattern using two buffers.
//
// TwoInABox facilitates a streaming data processing model where a producer
// and a consumer work in parallel on two separate slots. While the producer
// fills one slot, the consumer processes the other.
//
// Data: The type of data being produced and consumed.
// Duration: The duration type used for wait timeouts (defaults to nanoseconds).
template <typename Data, typename Duration = std::chrono::nanoseconds>
class TwoInABox {
private:
  struct DataWrapper {
    Data data;
    bool valid = false;
    bool produced = false;
    bool consumed = false;
  };

  std::array<DataWrapper, 2> data_;
  std::array<std::mutex, 2> data_mu_;
  std::array<std::condition_variable, 2> data_cv_;
  bool stop_;

  std::optional<std::thread> producer_;
  std::optional<std::thread> consumer_;

  Duration consumer_wait_period_;
  Duration producer_wait_period_;

public:
  // Constructs a TwoInABox instance.
  //
  // consumer_wait_period: The maximum time the producer waits for consumer to
  // consume data.
  // producer_wait_period: The maximum time the consumer waits for producer to
  // produce data.
  TwoInABox(const Duration& consumer_wait_period,
            const Duration& producer_wait_period)
      : stop_{false}, consumer_wait_period_{consumer_wait_period},
        producer_wait_period_{producer_wait_period} {}

  // Starts the producer and consumer threads.
  void Start() {
    producer_ = std::thread([this]() {
      int i = 0;
      while (!this->stop_) {
        std::unique_lock lock{data_mu_[i]};

        data_cv_[i].wait_for(lock, consumer_wait_period_, [this, i]() {
          return !this->data_[i].produced || this->data_[i].consumed;
        });
        data_[i].valid = Produce(data_[i].data);
        data_[i].produced = true;
        data_[i].consumed = false;
        data_cv_[i].notify_all();
        i = 1 - i;
      }
    });
    consumer_ = std::thread([this]() {
      int i = 0;
      while (!this->stop_) {
        std::unique_lock lock{data_mu_[i]};

        data_cv_[i].wait_for(lock, producer_wait_period_, [this, i]() {
          return this->data_[i].produced && !data_[i].consumed;
        });
        if (data_[i].valid) {
          Consume(data_[i].data);
        }
        data_[i].consumed = true;
        data_cv_[i].notify_all();
        i = 1 - i;
      }
    });
  }

  // Signals the threads to stop processing.
  void Stop() { stop_ = true; }

  // Joins the producer and consumer threads.
  void Join() {
    if (producer_.has_value())
      producer_->join();
    if (consumer_.has_value())
      consumer_->join();
  }

protected:
  // Producer implementation (must be implemented by derived class).
  //
  // data: Reference to the data object to be filled.
  // Returns true if data was successfully produced, false otherwise.
  virtual bool Produce(Data& data) = 0;

  // Consumer implementation (must be implemented by derived class).
  //
  // data: Constant reference to the data object to be processed.
  virtual void Consume(const Data& data) = 0;
};

} // namespace frozen_tundra

#endif