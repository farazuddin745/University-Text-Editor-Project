#pragma once

#include "TextBuffer.h"

// One change made to the document, small enough to be stored on the undo stack.
// It says: "at offset, the text `removed` was replaced by the text `inserted`".
// Undo does the opposite: it removes `inserted` and puts `removed` back.
struct TextEdit
{
    int offset = 0;         // 0-based position in the whole document
    TextBuffer removed;     // text that disappeared
    TextBuffer inserted;    // text that appeared

    bool isEmpty() const { return removed.isEmpty() && inserted.isEmpty(); }
};
