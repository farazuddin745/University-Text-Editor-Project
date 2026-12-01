#pragma once

#include "TextBuffer.h"

// Replacement algorithms work on plain text buffers; they do not touch the document.
// The controller applies the returned text to the document.
class ReplaceAlgorithms
{
public:
    // Replaces the occurrence number `occurrence` (1 = first). Returns false if
    // that occurrence does not exist. The new text is stored in `result`.
    static bool replaceOccurrence(const TextBuffer& original,
                                  const TextBuffer& pattern,
                                  const TextBuffer& replacement,
                                  bool caseSensitive, int occurrence,
                                  TextBuffer& result);

    // Replaces all non-overlapping occurrences. Returns how many were replaced.
    static int replaceAll(const TextBuffer& original,
                          const TextBuffer& pattern,
                          const TextBuffer& replacement,
                          bool caseSensitive, TextBuffer& result);
};
