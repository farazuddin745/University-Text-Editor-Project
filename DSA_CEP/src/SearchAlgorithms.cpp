#include "SearchAlgorithms.h"

// Our own case folding: only the letters A-Z are changed to a-z.
QChar SearchAlgorithms::normalized(QChar character, bool caseSensitive)
{
    const ushort code = character.unicode();
    if (!caseSensitive && code >= 'A' && code <= 'Z')
        return QChar(ushort(code + ('a' - 'A')));
    return character;
}

// prefix[i] = length of the longest proper prefix of pattern[0..i]
// that is also a suffix of it.
DynamicArray<int> SearchAlgorithms::buildPrefixTable(const TextBuffer& pattern,
                                                     bool caseSensitive)
{
    DynamicArray<int> prefix;
    for (int i = 0; i < pattern.size(); ++i)
        prefix.pushBack(0);

    int matched = 0;
    for (int i = 1; i < pattern.size(); ++i) {
        const QChar current = normalized(pattern.at(i), caseSensitive);

        while (matched > 0 &&
               current != normalized(pattern.at(matched), caseSensitive))
            matched = prefix[std::size_t(matched - 1)];

        if (current == normalized(pattern.at(matched), caseSensitive))
            ++matched;

        prefix[std::size_t(i)] = matched;
    }

    return prefix;
}

DynamicArray<int> SearchAlgorithms::findAll(const TextBuffer& text,
                                            const TextBuffer& pattern,
                                            bool caseSensitive)
{
    DynamicArray<int> matches;
    if (pattern.isEmpty() || text.isEmpty() || pattern.size() > text.size())
        return matches;

    const DynamicArray<int> prefix = buildPrefixTable(pattern, caseSensitive);
    int matched = 0;

    for (int i = 0; i < text.size(); ++i) {
        const QChar current = normalized(text.at(i), caseSensitive);

        while (matched > 0 &&
               current != normalized(pattern.at(matched), caseSensitive))
            matched = prefix[std::size_t(matched - 1)];

        if (current == normalized(pattern.at(matched), caseSensitive))
            ++matched;

        if (matched == pattern.size()) {
            matches.pushBack(i - pattern.size() + 1);
            // Retain the longest prefix to find overlapping occurrences.
            matched = prefix[std::size_t(matched - 1)];
        }
    }

    return matches;
}
