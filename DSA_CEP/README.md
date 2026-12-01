# DSA CEP — Modular Text Editor

A Qt Widgets / C++17 text editor. The source is split into small modules so the
core data structures and algorithms are separate from the window (GUI).

## Project layout

```text
DSA_CEP/
├── DSA_CEP.pro
├── main.cpp
├── include/
│   ├── DynamicArray.h
│   ├── Document.h
│   ├── FileManager.h
│   ├── MainWindow.h
│   ├── ReplaceAlgorithms.h
│   ├── SearchAlgorithms.h
│   ├── Stack.h
│   ├── TextBuffer.h
│   ├── TextEdit.h
│   └── TextEditorController.h
└── src/
    ├── Document.cpp
    ├── DocumentEditing.cpp
    ├── FileManager.cpp
    ├── MainWindow.cpp
    ├── ReplaceAlgorithms.cpp
    ├── SearchAlgorithms.cpp
    └── TextEditorController.cpp
```

## Which file does what?

| File | Responsibility |
|---|---|
| `DynamicArray.h` | Our own resizable array (capacity doubles when full) |
| `TextBuffer.h` | Our own string type: a `DynamicArray` of characters with insert/erase/slice |
| `Stack.h` | Our own stack (LIFO) built on a singly linked list |
| `TextEdit.h` | One edit = offset + removed text + inserted text (one undo entry) |
| `Document.cpp` | Doubly linked list of lines: creation, cleanup, offsets, counts |
| `DocumentEditing.cpp` | Insert, range delete, line delete, text diff, revert (undo) |
| `SearchAlgorithms.cpp` | KMP (Knuth-Morris-Pratt) search, own case folding |
| `ReplaceAlgorithms.cpp` | Replace the n-th occurrence / replace all (text in, text out) |
| `FileManager.cpp` | Open/read (own CRLF conversion) and safe save |
| `TextEditorController.cpp` | Connects the window to the modules; validation and messages |
| `MainWindow.cpp` | User interface only (Qt Widgets, written in code) |

Qt is used only for the window, the file dialogs, file reading/writing and the
`QString` that crosses the border to the window. Every algorithm and data
structure works on our own `TextBuffer`, `DynamicArray`, linked list and `Stack`.

## Data structures and algorithms

1. **Doubly linked list (document):** one node per line (`previous`, `next`).
   Insertion and deletion of lines only change links.
2. **Dynamic array (`DynamicArray`):** stores the characters of each line
   (`TextBuffer`), the KMP prefix table, the list of matches and the split lines.
3. **Stack (undo):** `Stack<TextEdit>` is a linked-list stack. Only `push` and
   `pop` on the top exist, so it is a real stack. Each entry is one small edit,
   not a copy of the whole document.
4. **KMP search:** builds a prefix table and scans the text once without going
   back. It reports overlapping matches too.

### How undo works
Every change is turned into a `TextEdit` ("at offset X, text A was replaced by
text B"). `Undo` pops the top edit and does the opposite: delete B, insert A.
Typing, insert, delete range, delete line, replace and replace all all use the
same mechanism. There is no fixed history limit (the stack is a linked list).

### Replace a chosen occurrence
Search first. Click one result in the results list, then press **Replace** to
replace exactly that occurrence (result 1 = first, 2 = second ...). If no result
is selected, **Replace** replaces the first occurrence. **Replace all** replaces
every (non-overlapping) occurrence.

## Time complexity

Let `N` be the number of characters in the document, `M` the search-string
length, `L` the number of lines, `K` the number of matches, `R` the
replacement length, `S` the length of one line and `E` the size of one edit.

| Operation | Time | Explanation |
|---|---:|---|
| Search (KMP) | `O(N + M)` | Prefix table plus one scan |
| Offsets to line/column | `O(N + K)` | One forward pass through sorted matches |
| Find a line node | `O(min(line, L-line))` | Start from the closer end of the list |
| Insert within one line | `O(S + inserted)` | Characters after the position shift |
| Insert text with new lines | `O(S + inserted)` | Only the new line nodes are created |
| Delete within one line | `O(S)` | Characters after the range shift |
| Delete across lines | `O(S + removed)` | Join boundary text, unlink removed nodes |
| Delete a line | `O(L + S)` | Locate the line, then unlink in `O(1)` |
| Replace n-th occurrence | `O(N + M)` | KMP, then build the new text once |
| Replace all | `O(N + M + K*R)` | KMP, then one output pass |
| Typing in the editor | `O(N)` | Old and new text are compared (common prefix/suffix) |
| Stack push / pop | `O(1)` | Only the top node changes |
| Undo one edit | `O(L + S + E)` | Offsets to positions, then one delete + one insert |
| `DynamicArray` push | `O(1)` amortized | Capacity doubles when full |

Space: the document needs `O(N)`. The undo stack needs `O(E)` per edit, so a
small edit stays small. Only replace-all (many changes far apart) can store a
large edit (at most the size of the document).

## Limitations

- Undo only (no redo).
- The undo stack has no size limit; a very long session uses more memory.
- Case-insensitive search folds only the letters A-Z (not accented letters).
- Positions are UTF-16 units (same as the Qt editor), so an emoji counts as 2.
- The editor sends the whole text on every change, so typing is `O(N)`.
- Very large files (hundreds of MB) are not supported.

## Build in Qt Creator

1. Extract the ZIP archive.
2. Open `DSA_CEP.pro` in Qt Creator.
3. Select a Qt 6 kit (Desktop Qt MinGW 64-bit) and click Configure Project.
4. Build and run.

Adding a new C++ source file later requires adding it to `SOURCES` (and its
header to `HEADERS`) in `DSA_CEP.pro`.

## Qt parts to know when explaining the code

| Topic | Where | Short explanation |
|---|---|---|
| `QT += widgets` | `DSA_CEP.pro` | Tells qmake to link the Qt Widgets library |
| `QApplication` | `main.cpp` | Starts the event loop (`app.exec()`) that waits for clicks and key presses |
| `Q_OBJECT` and `signals:` | `TextEditorController.h`, `MainWindow.h` | Needed for signals/slots; qmake runs the `moc` tool automatically |
| `connect(sender, signal, receiver, function)` | `MainWindow.cpp` | When the signal is emitted (button clicked, document changed) the function runs |
| Signal `documentChanged()` | `TextEditorController.cpp` | The controller announces a change; the window refreshes the editor |
| `QString`, `QVector` | `MainWindow`, controller border, `FileManager` | Qt types used only to talk to the window and files; the core uses `TextBuffer` / `DynamicArray` |
| Layouts (`QVBoxLayout`, `QHBoxLayout`) | `MainWindow::buildUi()` | Arrange the buttons and fields automatically; no `.ui` file is used |

## Position convention

The window displays line and column values starting at 1. C++ uses zero-based
positions. A deletion's end position is exclusive.
