#pragma once

#include "DynamicArray.h"
#include "TextBuffer.h"

// String-search algorithm used by the editor (written by us, not from a library).
class SearchAlgorithms
{
public:
    // Knuth-Morris-Pratt search. Returns every start offset, including overlaps.
    static DynamicArray<int> findAll(const TextBuffer& text,
                                     const TextBuffer& pattern,
                                     bool caseSensitive = false);

private:
    static QChar normalized(QChar character, bool caseSensitive);
    static DynamicArray<int> buildPrefixTable(const TextBuffer& pattern,
                                              bool caseSensitive);
};
