#pragma once

#include <array>

template <typename T, std::size_t N> class CyclicBuffer {
public:
  CyclicBuffer() : head(0), tail(0), count(0) {}

  void push(const T &value) {
    if (count >= N) {
      buffer[head] = value;
      head = (head + 1) % N;
      tail = (tail + 1) % N;
      return;
    }

    buffer[head] = value;
    head = (head + 1) % N;
    count++;
  }

  T operator[](std::size_t index) const {
    if (index >= count) {
      return T();
    }
    std::size_t actual_index = (tail + index) % N;
    return buffer[actual_index];
  }

  T peek() const {
    if (count <= 0) {
      return T();
    }
    return buffer[tail];
  }

  T pop() {
    if (count <= 0) {
      return T();
    }

    T value = buffer[tail];
    tail = (tail + 1) % N;
    count--;
    return value;
  }

  std::size_t size() const { return count; }
  std::size_t capacity() const { return N; }

private:
  std::array<T, N> buffer;
  std::size_t head = 0;
  std::size_t tail = 0;
  std::size_t count = 0;
};