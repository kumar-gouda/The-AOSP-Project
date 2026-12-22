#include <gtest/gtest.h>
#include "ring_buffer.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

using namespace aosp::mastery;

namespace {

struct NonDefaultItem {
    int id;
    NonDefaultItem() = delete;
    explicit NonDefaultItem(int value) : id(value) {}
};

} // namespace

TEST(RingBufferTest, BasicPushPop) {
    RingBuffer<int> buf(3U);
    EXPECT_TRUE(buf.empty());
    EXPECT_EQ(buf.size(), std::size_t{0});

    EXPECT_TRUE(buf.push(10));
    EXPECT_TRUE(buf.push(20));
    EXPECT_TRUE(buf.push(30));
    EXPECT_TRUE(buf.full());
    EXPECT_FALSE(buf.push(40));

    const auto val1 = buf.pop();
    ASSERT_TRUE(val1.has_value());
    EXPECT_EQ(val1.value(), 10);

    const auto val2 = buf.pop();
    ASSERT_TRUE(val2.has_value());
    EXPECT_EQ(val2.value(), 20);

    const auto val3 = buf.pop();
    ASSERT_TRUE(val3.has_value());
    EXPECT_EQ(val3.value(), 30);

    EXPECT_TRUE(buf.empty());
    EXPECT_FALSE(buf.pop().has_value());
}

TEST(RingBufferTest, ZeroCapacityIsSafe) {
    RingBuffer<int> buf(0U);
    EXPECT_EQ(buf.capacity(), std::size_t{0});
    EXPECT_EQ(buf.size(), std::size_t{0});
    EXPECT_TRUE(buf.empty());
    EXPECT_TRUE(buf.full());
    EXPECT_FALSE(buf.push(1));
    EXPECT_FALSE(buf.push_wait_for(1, std::chrono::milliseconds(5)));
    EXPECT_FALSE(buf.pop().has_value());
    EXPECT_FALSE(buf.pop_wait_for(std::chrono::milliseconds(5)).has_value());
}

TEST(RingBufferTest, MoveOnlyTypes) {
    RingBuffer<std::unique_ptr<std::string>> buf(2U);
    auto p1 = std::make_unique<std::string>("SensorPacket1");
    auto p2 = std::make_unique<std::string>("SensorPacket2");

    EXPECT_TRUE(buf.push(std::move(p1)));
    EXPECT_TRUE(buf.push(std::move(p2)));

    auto popped1 = buf.pop();
    ASSERT_TRUE(popped1.has_value());
    EXPECT_EQ(*popped1.value(), "SensorPacket1");

    auto popped2 = buf.pop();
    ASSERT_TRUE(popped2.has_value());
    EXPECT_EQ(*popped2.value(), "SensorPacket2");
}

TEST(RingBufferTest, NonDefaultConstructibleType) {
    RingBuffer<NonDefaultItem> buf(2U);
    EXPECT_TRUE(buf.push(NonDefaultItem{42}));
    const auto popped = buf.pop();
    ASSERT_TRUE(popped.has_value());
    EXPECT_EQ(popped->id, 42);
}

TEST(RingBufferTest, MovedFromBufferRemainsSafe) {
    RingBuffer<int> original(3U);
    ASSERT_TRUE(original.push(1));
    ASSERT_TRUE(original.push(2));

    // Move constructor
    RingBuffer<int> moved_ctor(std::move(original));
    EXPECT_EQ(original.capacity(), std::size_t{0});
    EXPECT_EQ(original.size(), std::size_t{0});
    EXPECT_TRUE(original.empty());
    EXPECT_TRUE(original.stopped());
    EXPECT_FALSE(original.push(99));
    EXPECT_FALSE(original.pop().has_value());

    // Move assignment
    RingBuffer<int> moved_assign(1U);
    moved_assign = std::move(moved_ctor);
    EXPECT_EQ(moved_ctor.capacity(), std::size_t{0});
    EXPECT_EQ(moved_ctor.size(), std::size_t{0});
    EXPECT_TRUE(moved_ctor.empty());
    EXPECT_TRUE(moved_ctor.stopped());
    EXPECT_FALSE(moved_ctor.push(99));
    EXPECT_FALSE(moved_ctor.pop().has_value());

    const auto v1 = moved_assign.pop();
    const auto v2 = moved_assign.pop();
    ASSERT_TRUE(v1.has_value());
    ASSERT_TRUE(v2.has_value());
    EXPECT_EQ(*v1, 1);
    EXPECT_EQ(*v2, 2);
}

TEST(RingBufferTest, BlockingWaitAndStop) {
    RingBuffer<int> buf(1U);

    std::thread producer([&]() {
        std::this_thread::sleep_for(std::chrono::milliseconds(15));
        EXPECT_TRUE(buf.push_wait_for(77, std::chrono::milliseconds(500)));
    });

    const auto val = buf.pop_wait_for(std::chrono::milliseconds(500));
    ASSERT_TRUE(val.has_value());
    EXPECT_EQ(*val, 77);
    producer.join();

    std::thread stopper([&]() {
        std::this_thread::sleep_for(std::chrono::milliseconds(15));
        buf.stop();
    });
    EXPECT_FALSE(buf.pop_wait_for(std::chrono::milliseconds(500)).has_value());
    stopper.join();
    EXPECT_TRUE(buf.stopped());
    EXPECT_FALSE(buf.push(1));
}

TEST(RingBufferTest, MultiThreadedProducerConsumer) {
    RingBuffer<std::size_t> buf(100U);
    constexpr std::size_t num_items = 1000U;

    std::thread producer([&]() {
        for (std::size_t i = 0U; i < num_items; ++i) {
            while (!buf.push(i)) {
                std::this_thread::yield();
            }
        }
    });

    std::vector<std::size_t> consumed;
    consumed.reserve(num_items);
    std::thread consumer([&]() {
        while (consumed.size() < num_items) {
            const auto val = buf.pop();
            if (val.has_value()) {
                consumed.push_back(*val);
            } else {
                std::this_thread::yield();
            }
        }
    });

    producer.join();
    consumer.join();

    ASSERT_EQ(consumed.size(), num_items);
    for (std::size_t i = 0U; i < num_items; ++i) {
        EXPECT_EQ(consumed[i], i);
    }
}

TEST(RingBufferTest, PushOverwritePreservesBufferedItemsWhenStopped) {
    RingBuffer<int> zero_buf(0U);
    EXPECT_FALSE(zero_buf.push_overwrite(1));
    EXPECT_TRUE(zero_buf.empty());

    RingBuffer<int> buf(3U);
    EXPECT_TRUE(buf.push_overwrite(1));
    EXPECT_TRUE(buf.push_overwrite(2));
    EXPECT_TRUE(buf.push_overwrite(3));
    EXPECT_TRUE(buf.push_overwrite(4)); // Evicts 1
    EXPECT_EQ(buf.size(), std::size_t{3});

    buf.stop();
    EXPECT_FALSE(buf.push_overwrite(5));
    EXPECT_FALSE(buf.push_overwrite(6));
    EXPECT_FALSE(buf.push_overwrite(7));
    EXPECT_EQ(buf.size(), std::size_t{3});

    EXPECT_EQ(buf.pop(), std::optional<int>{2});
    EXPECT_EQ(buf.pop(), std::optional<int>{3});
    EXPECT_EQ(buf.pop(), std::optional<int>{4});
    EXPECT_FALSE(buf.pop().has_value());
}

TEST(RingBufferTest, ConcurrentPushOverwrite) {
    constexpr std::size_t cap = 16U;
    constexpr std::size_t num_producers = 4U;
    constexpr std::size_t items_per_producer = 500U;
    RingBuffer<std::size_t> buf(cap);

    std::atomic<std::size_t> popped_count{0U};
    std::atomic<std::size_t> max_observed_size{0U};
    std::atomic<bool> producers_done{false};

    auto record_max = [&](std::size_t s) {
        std::size_t cur = max_observed_size.load();
        while (s > cur && !max_observed_size.compare_exchange_weak(cur, s)) {}
    };

    std::vector<std::thread> producers;
    producers.reserve(num_producers);
    for (std::size_t p = 0U; p < num_producers; ++p) {
        producers.emplace_back([&, p]() {
            for (std::size_t i = 0U; i < items_per_producer; ++i) {
                EXPECT_TRUE(buf.push_overwrite(p * items_per_producer + i));
                record_max(buf.size());
            }
        });
    }

    std::thread consumer([&]() {
        while (!producers_done.load() || !buf.empty()) {
            const auto val = buf.pop_wait_for(std::chrono::milliseconds(10));
            if (val.has_value()) {
                EXPECT_LT(*val, num_producers * items_per_producer);
                popped_count.fetch_add(1U);
            }
        }
    });

    for (auto& t : producers) {
        t.join();
    }
    producers_done.store(true);
    buf.stop();
    consumer.join();

    EXPECT_LE(max_observed_size.load(), cap);
    EXPECT_TRUE(buf.empty());
    EXPECT_GT(popped_count.load(), std::size_t{0});
    EXPECT_LE(popped_count.load(), num_producers * items_per_producer);
}

TEST(RingBufferTest, MultiProducerMultiConsumer) {
    constexpr std::size_t cap = 32U;
    constexpr std::size_t num_producers = 4U;
    constexpr std::size_t num_consumers = 4U;
    constexpr std::size_t items_per_producer = 300U;
    constexpr std::size_t total_items = num_producers * items_per_producer;

    RingBuffer<std::size_t> buf(cap);
    std::mutex results_mutex;
    std::vector<std::size_t> results;
    results.reserve(total_items);
    std::atomic<std::size_t> consumed_total{0U};

    std::vector<std::thread> consumers;
    consumers.reserve(num_consumers);
    for (std::size_t c = 0U; c < num_consumers; ++c) {
        consumers.emplace_back([&]() {
            std::vector<std::size_t> local;
            while (true) {
                const auto val = buf.pop_wait_for(std::chrono::milliseconds(200));
                if (val.has_value()) {
                    local.push_back(*val);
                    consumed_total.fetch_add(1U);
                } else if (buf.stopped() && buf.empty()) {
                    break;
                }
            }
            std::lock_guard<std::mutex> lock(results_mutex);
            results.insert(results.end(), local.begin(), local.end());
        });
    }

    std::vector<std::thread> producers;
    producers.reserve(num_producers);
    for (std::size_t p = 0U; p < num_producers; ++p) {
        producers.emplace_back([&, p]() {
            for (std::size_t i = 0U; i < items_per_producer; ++i) {
                const std::size_t id = p * items_per_producer + i;
                ASSERT_TRUE(buf.push_wait_for(id, std::chrono::milliseconds(5000)));
            }
        });
    }

    for (auto& t : producers) {
        t.join();
    }
    buf.stop();
    for (auto& t : consumers) {
        t.join();
    }

    ASSERT_EQ(consumed_total.load(), total_items);
    ASSERT_EQ(results.size(), total_items);
    std::sort(results.begin(), results.end());
    for (std::size_t i = 0U; i < total_items; ++i) {
        EXPECT_EQ(results[i], i);
    }
}

TEST(RingBufferTest, PushWaitForBlocksUntilPopOrStop) {
    RingBuffer<int> buf(2U);
    ASSERT_TRUE(buf.push(1));
    ASSERT_TRUE(buf.push(2));
    ASSERT_TRUE(buf.full());

    // Must time out when buffer stays full.
    EXPECT_FALSE(buf.push_wait_for(3, std::chrono::milliseconds(25)));
    EXPECT_EQ(buf.size(), std::size_t{2});

    // Must unblock and succeed once a consumer pops an item.
    std::atomic<bool> pushed_after_pop{false};
    std::thread producer1([&]() {
        pushed_after_pop.store(buf.push_wait_for(3, std::chrono::milliseconds(2000)));
    });
    std::this_thread::sleep_for(std::chrono::milliseconds(25));
    EXPECT_EQ(buf.pop(), std::optional<int>{1});
    producer1.join();
    EXPECT_TRUE(pushed_after_pop.load());
    EXPECT_TRUE(buf.full());

    // Must wake immediately and return false when stop() is called while full.
    std::atomic<bool> stop_test_result{true};
    const auto start = std::chrono::steady_clock::now();
    std::thread producer2([&]() {
        stop_test_result.store(buf.push_wait_for(4, std::chrono::milliseconds(5000)));
    });
    std::this_thread::sleep_for(std::chrono::milliseconds(25));
    buf.stop();
    producer2.join();
    const auto elapsed = std::chrono::steady_clock::now() - start;

    EXPECT_FALSE(stop_test_result.load());
    EXPECT_LT(elapsed, std::chrono::milliseconds(2000));
    EXPECT_EQ(buf.pop(), std::optional<int>{2});
    EXPECT_EQ(buf.pop(), std::optional<int>{3});
    EXPECT_FALSE(buf.pop().has_value());
}
