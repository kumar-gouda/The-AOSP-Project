#include <gtest/gtest.h>
#include "ring_buffer.hpp"

#include <chrono>
#include <cstddef>
#include <memory>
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
