#pragma once

#include <cstddef>
#include <stdexcept>
#include <utility>

// A simple resizable array (like a hand-made vector).
// The capacity doubles when it is full, so pushBack is O(1) amortized.
// insertBlock / eraseRange shift the elements after the position: O(n).
template <typename T>
class DynamicArray
{
public:
    DynamicArray() = default;

    DynamicArray(const DynamicArray& other) { copyFrom(other); }

    DynamicArray(DynamicArray&& other) noexcept { steal(other); }

    DynamicArray& operator=(const DynamicArray& other)
    {
        if (this != &other) {
            release();
            copyFrom(other);
        }
        return *this;
    }

    DynamicArray& operator=(DynamicArray&& other) noexcept
    {
        if (this != &other) {
            release();
            steal(other);
        }
        return *this;
    }

    ~DynamicArray() { release(); }

    void pushBack(const T& value)
    {
        reserve(m_size + 1);
        m_data[m_size] = value;
        ++m_size;
    }

    void popBack()
    {
        if (m_size == 0)
            throw std::out_of_range("Cannot pop from an empty DynamicArray.");
        --m_size;
    }

    // Inserts count items (copied from source) before position index.
    void insertBlock(std::size_t index, const T* source, std::size_t count)
    {
        if (index > m_size)
            throw std::out_of_range("DynamicArray insert position out of range.");
        if (count == 0)
            return;

        reserve(m_size + count);

        // Shift the tail to the right, starting from the end.
        for (std::size_t i = m_size; i > index; --i)
            m_data[i - 1 + count] = std::move(m_data[i - 1]);

        for (std::size_t i = 0; i < count; ++i)
            m_data[index + i] = source[i];

        m_size += count;
    }

    // Removes count items starting at index and shifts the tail to the left.
    void eraseRange(std::size_t index, std::size_t count)
    {
        if (index > m_size || count > m_size - index)
            throw std::out_of_range("DynamicArray erase range out of range.");

        for (std::size_t i = index + count; i < m_size; ++i)
            m_data[i - count] = std::move(m_data[i]);

        m_size -= count;
    }

    T& operator[](std::size_t index)
    {
        if (index >= m_size)
            throw std::out_of_range("DynamicArray index out of range.");
        return m_data[index];
    }

    const T& operator[](std::size_t index) const
    {
        if (index >= m_size)
            throw std::out_of_range("DynamicArray index out of range.");
        return m_data[index];
    }

    T& back() { return (*this)[m_size - 1]; }
    const T& back() const { return (*this)[m_size - 1]; }

    const T* data() const { return m_data; }

    bool empty() const { return m_size == 0; }
    std::size_t size() const { return m_size; }

    void clear() { m_size = 0; }

private:
    void reserve(std::size_t minimumCapacity)
    {
        if (minimumCapacity <= m_capacity)
            return;

        std::size_t newCapacity = m_capacity == 0 ? 8 : m_capacity;
        while (newCapacity < minimumCapacity)
            newCapacity *= 2;

        T* newData = new T[newCapacity];
        for (std::size_t i = 0; i < m_size; ++i)
            newData[i] = std::move(m_data[i]);

        delete[] m_data;
        m_data = newData;
        m_capacity = newCapacity;
    }

    void copyFrom(const DynamicArray& other)
    {
        if (other.m_size == 0)
            return;
        reserve(other.m_size);
        for (std::size_t i = 0; i < other.m_size; ++i)
            m_data[i] = other.m_data[i];
        m_size = other.m_size;
    }

    void steal(DynamicArray& other)
    {
        m_data = other.m_data;
        m_size = other.m_size;
        m_capacity = other.m_capacity;
        other.m_data = nullptr;
        other.m_size = 0;
        other.m_capacity = 0;
    }

    void release()
    {
        delete[] m_data;
        m_data = nullptr;
        m_size = 0;
        m_capacity = 0;
    }

    T* m_data = nullptr;
    std::size_t m_size = 0;
    std::size_t m_capacity = 0;
};
