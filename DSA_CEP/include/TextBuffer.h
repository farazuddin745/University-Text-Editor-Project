#pragma once

#include "DynamicArray.h"

#include <QChar>
#include <QString>

// A string of characters stored in our own DynamicArray.
// All the editor algorithms work on TextBuffer, not on QString.
// QString is only used at the border with Qt (window and file dialogs).
class TextBuffer
{
public:
    TextBuffer() = default;

    static TextBuffer fromQString(const QString& source)
    {
        TextBuffer buffer;
        for (int i = 0; i < source.size(); ++i)
            buffer.append(source.at(i));
        return buffer;
    }

    QString toQString() const
    {
        QString result;
        result.reserve(size());
        for (int i = 0; i < size(); ++i)
            result.append(at(i));
        return result;
    }

    int size() const { return int(m_chars.size()); }
    bool isEmpty() const { return m_chars.empty(); }
    QChar at(int index) const { return m_chars[std::size_t(index)]; }

    void clear() { m_chars.clear(); }

    void append(QChar character) { m_chars.pushBack(character); }

    void append(const TextBuffer& other)
    {
        for (int i = 0; i < other.size(); ++i)
            m_chars.pushBack(other.at(i));
    }

    // Appends other[from .. to) (to is excluded).
    void appendRange(const TextBuffer& other, int from, int to)
    {
        for (int i = from; i < to; ++i)
            m_chars.pushBack(other.at(i));
    }

    // Inserts other before position pos: O(size).
    void insert(int pos, const TextBuffer& other)
    {
        m_chars.insertBlock(std::size_t(pos), other.m_chars.data(),
                            std::size_t(other.size()));
    }

    // Removes count characters starting at pos: O(size).
    void erase(int pos, int count)
    {
        m_chars.eraseRange(std::size_t(pos), std::size_t(count));
    }

    // Returns a copy of [from .. to).
    TextBuffer slice(int from, int to) const
    {
        TextBuffer result;
        result.appendRange(*this, from, to);
        return result;
    }

private:
    DynamicArray<QChar> m_chars;
};
