#pragma once

#include <stdexcept>

// A stack (LIFO) built on a singly linked list.
// push and pop only touch the top node, so both are O(1).
template <typename T>
class Stack
{
private:
    struct Node
    {
        T value;
        Node* next;

        Node(const T& v, Node* n) : value(v), next(n) {}
    };

public:
    Stack() = default;
    Stack(const Stack&) = delete;
    Stack& operator=(const Stack&) = delete;

    ~Stack() { clear(); }

    void push(const T& value)
    {
        m_top = new Node(value, m_top);
        ++m_size;
    }

    T pop()
    {
        if (!m_top)
            throw std::out_of_range("Cannot pop from an empty Stack.");

        Node* node = m_top;
        T value = node->value;
        m_top = node->next;
        delete node;
        --m_size;
        return value;
    }

    bool empty() const { return m_top == nullptr; }
    int size() const { return m_size; }

    void clear()
    {
        while (m_top) {
            Node* next = m_top->next;
            delete m_top;
            m_top = next;
        }
        m_size = 0;
    }

private:
    Node* m_top = nullptr;
    int m_size = 0;
};
