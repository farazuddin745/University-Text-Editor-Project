#include "ReplaceAlgorithms.h"

#include "SearchAlgorithms.h"

bool ReplaceAlgorithms::replaceOccurrence(const TextBuffer& original,
                                          const TextBuffer& pattern,
                                          const TextBuffer& replacement,
                                          bool caseSensitive, int occurrence,
                                          TextBuffer& result)
{
    if (pattern.isEmpty() || occurrence < 1)
        return false;

    const DynamicArray<int> matches =
        SearchAlgorithms::findAll(original, pattern, caseSensitive);
    if (std::size_t(occurrence) > matches.size())
        return false;

    const int position = matches[std::size_t(occurrence - 1)];

    result.clear();
    result.appendRange(original, 0, position);
    result.append(replacement);
    result.appendRange(original, position + pattern.size(), original.size());
    return true;
}

int ReplaceAlgorithms::replaceAll(const TextBuffer& original,
                                  const TextBuffer& pattern,
                                  const TextBuffer& replacement,
                                  bool caseSensitive, TextBuffer& result)
{
    if (pattern.isEmpty())
        return 0;

    const DynamicArray<int> matches =
        SearchAlgorithms::findAll(original, pattern, caseSensitive);
    if (matches.empty())
        return 0;

    // Replacement uses non-overlapping matches, as text editors normally do.
    result.clear();
    int copiedUntil = 0;
    int count = 0;
    for (std::size_t i = 0; i < matches.size(); ++i) {
        const int position = matches[i];
        if (position < copiedUntil)
            continue; // overlaps the previous replaced match

        result.appendRange(original, copiedUntil, position);
        result.append(replacement);
        copiedUntil = position + pattern.size();
        ++count;
    }
    result.appendRange(original, copiedUntil, original.size());
    return count;
}
