#pragma once

#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <mutex>
#include <optional>
#include <utility>
#include <vector>

namespace aosp::mastery {

/**
 * @brief Thread-safe fixed-capacity circular ring buffer (C++17, no exceptions required).
 *
 * Uses std::vector<std::optional<T>> so non-default-constructible and move-only
 * types work cleanly and popped elements are destroyed immediately.
 * Move operations leave the moved-from instance in a valid empty state
 * (capacity == 0, count == 0, head == 0, tail == 0, storage empty).
 */
template <typename T>
class RingBuffer {
public:
    explicit RingBuffer(std::size_t capacity)
        : m_capacity(capacity),
          m_head(0U),
          m_tail(0U),
          m_count(0U),
          m_stopped(false),
          m_storage(capacity) {}

    RingBuffer(const RingBuffer&) = delete;
    RingBuffer& operator=(const RingBuffer&) = delete;

    RingBuffer(RingBuffer&& other) noexcept
        : m_capacity(0U),
          m_head(0U),
          m_tail(0U),
          m_count(0U),
          m_stopped(false) {
        std::unique_lock<std::mutex> lock(other.m_mutex);
        m_capacity = std::exchange(other.m_capacity, 0U);
        m_head = std::exchange(other.m_head, 0U);
        m_tail = std::exchange(other.m_tail, 0U);
        m_count = std::exchange(other.m_count, 0U);
        m_stopped = std::exchange(other.m_stopped, true);
        m_storage = std::move(other.m_storage);
        other.m_storage.clear();
        other.m_cv_not_empty.notify_all();
        other.m_cv_not_full.notify_all();
    }

    RingBuffer& operator=(RingBuffer&& other) noexcept {
        if (this != &other) {
            std::scoped_lock lock(m_mutex, other.m_mutex);
            m_capacity = std::exchange(other.m_capacity, 0U);
            m_head = std::exchange(other.m_head, 0U);
            m_tail = std::exchange(other.m_tail, 0U);
            m_count = std::exchange(other.m_count, 0U);
            m_stopped = std::exchange(other.m_stopped, true);
            m_storage = std::move(other.m_storage);
            other.m_storage.clear();
            m_cv_not_empty.notify_all();
            m_cv_not_full.notify_all();
            other.m_cv_not_empty.notify_all();
            other.m_cv_not_full.notify_all();
        }
        return *this;
    }

    ~RingBuffer() = default;

    /**
     * @brief Non-blocking push by copy.
     * @return true if stored, false if capacity is 0, stopped, or buffer is full.
     */
    bool push(const T& item) {
        std::unique_lock<std::mutex> lock(m_mutex);
        if (m_stopped || m_capacity == 0U || m_count >= m_capacity) {
            return false;
        }
        m_storage[m_head].emplace(item);
        m_head = (m_head + std::size_t{1}) % m_capacity;
        ++m_count;
        lock.unlock();
        m_cv_not_empty.notify_one();
        return true;
    }

    /**
     * @brief Non-blocking push by move.
     * @return true if stored, false if capacity is 0, stopped, or buffer is full.
     */
    bool push(T&& item) {
        std::unique_lock<std::mutex> lock(m_mutex);
        if (m_stopped || m_capacity == 0U || m_count >= m_capacity) {
            return false;
        }
        m_storage[m_head].emplace(std::move(item));
        m_head = (m_head + std::size_t{1}) % m_capacity;
        ++m_count;
        lock.unlock();
        m_cv_not_empty.notify_one();
        return true;
    }

    /**
     * @brief Non-blocking push that evicts the oldest item when full.
     *
     * Unlike calling push() followed by pop()+push(), this executes atomically
     * under m_mutex and never discards buffered items when stopped or zero-capacity.
     * @return true if stored, false if capacity is 0 or stopped.
     */
    bool push_overwrite(T item) {
        std::unique_lock<std::mutex> lock(m_mutex);
        if (m_stopped || m_capacity == 0U) {
            return false;
        }
        if (m_count >= m_capacity) {
            m_storage[m_tail].reset();
            m_tail = (m_tail + std::size_t{1}) % m_capacity;
            --m_count;
        }
        m_storage[m_head].emplace(std::move(item));
        m_head = (m_head + std::size_t{1}) % m_capacity;
        ++m_count;
        lock.unlock();
        m_cv_not_empty.notify_one();
        return true;
    }

    /**
     * @brief Blocking push with timeout (wakes on pop() or stop()).
     */
    bool push_wait_for(T item, std::chrono::milliseconds timeout) {
        std::unique_lock<std::mutex> lock(m_mutex);
        if (m_capacity == 0U) {
            return false;
        }
        const bool ready = m_cv_not_full.wait_for(
            lock, timeout, [this]() { return m_stopped || m_count < m_capacity; });
        if (!ready || m_stopped || m_capacity == 0U || m_count >= m_capacity) {
            return false;
        }
        m_storage[m_head].emplace(std::move(item));
        m_head = (m_head + std::size_t{1}) % m_capacity;
        ++m_count;
        lock.unlock();
        m_cv_not_empty.notify_one();
        return true;
    }

    /**
     * @brief Non-blocking pop.
     * @return Popped item, or std::nullopt if empty.
     */
    std::optional<T> pop() {
        std::unique_lock<std::mutex> lock(m_mutex);
        if (m_count == 0U || m_capacity == 0U) {
            return std::nullopt;
        }
        T item = std::move(*m_storage[m_tail]);
        m_storage[m_tail].reset();
        m_tail = (m_tail + std::size_t{1}) % m_capacity;
        --m_count;
        lock.unlock();
        m_cv_not_full.notify_one();
        return item;
    }

    /**
     * @brief Blocking pop with timeout (wakes on push() or stop()).
     */
    std::optional<T> pop_wait_for(std::chrono::milliseconds timeout) {
        std::unique_lock<std::mutex> lock(m_mutex);
        const bool ready = m_cv_not_empty.wait_for(
            lock, timeout, [this]() { return m_stopped || m_count > 0U; });
        if (!ready || m_count == 0U || m_capacity == 0U) {
            return std::nullopt;
        }
        T item = std::move(*m_storage[m_tail]);
        m_storage[m_tail].reset();
        m_tail = (m_tail + std::size_t{1}) % m_capacity;
        --m_count;
        lock.unlock();
        m_cv_not_full.notify_one();
        return item;
    }

    /**
     * @brief Signals waiting producers and consumers to exit cleanly.
     */
    void stop() noexcept {
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_stopped = true;
        }
        m_cv_not_empty.notify_all();
        m_cv_not_full.notify_all();
    }

    [[nodiscard]] std::size_t size() const noexcept {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_count;
    }

    [[nodiscard]] std::size_t capacity() const noexcept {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_capacity;
    }

    [[nodiscard]] bool empty() const noexcept {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_count == 0U;
    }

    [[nodiscard]] bool full() const noexcept {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_count == m_capacity;
    }

    [[nodiscard]] bool stopped() const noexcept {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_stopped;
    }

private:
    std::size_t m_capacity;
    std::size_t m_head;
    std::size_t m_tail;
    std::size_t m_count;
    bool m_stopped;
    std::vector<std::optional<T>> m_storage;
    mutable std::mutex m_mutex;
    std::condition_variable m_cv_not_empty;
    std::condition_variable m_cv_not_full;
};

} // namespace aosp::mastery
