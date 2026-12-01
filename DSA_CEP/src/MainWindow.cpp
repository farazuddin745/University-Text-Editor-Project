#include "MainWindow.h"

#include <QCheckBox>
#include <QCloseEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QKeyEvent>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QShortcut>
#include <QStatusBar>
#include <QTextCharFormat>
#include <QTextCursor>
#include <QTextEdit>
#include <QVBoxLayout>
#include <QWidget>

namespace {
const int MaxColumn = 1000000;
const char* TextFilter = "Text files (*.txt);;All files (*)";
}

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    buildUi();
    connectController();

    updateTitle();
    updateStatusLabels();
    statusBar()->showMessage("Ready");
}

// ---------------------------------------------------------------------------
// Building the window
// ---------------------------------------------------------------------------

void MainWindow::buildUi()
{
    resize(1000, 700);

    m_editor = new QPlainTextEdit;
    m_editor->setPlaceholderText("Start typing your document here...");
    m_editor->setFont(QFont("Consolas", 11));
    // Undo is handled by our own undo Stack, not by the built-in Qt undo.
    m_editor->setUndoRedoEnabled(false);
    m_editor->installEventFilter(this);

    m_searchField = new QLineEdit;
    m_searchField->setPlaceholderText("Search for text...");
    m_replaceField = new QLineEdit;
    m_replaceField->setPlaceholderText("Replace with...");
    m_caseBox = new QCheckBox("Match case");

    m_resultsList = new QListWidget;
    m_resultsList->setMaximumHeight(90);
    m_resultsList->hide();

    auto* central = new QWidget;
    auto* layout = new QVBoxLayout(central);

    // Row 1: file, undo and position-based editing buttons
    auto* toolbar = new QHBoxLayout;
    const auto addButton = [&](const QString& label, auto callback) {
        auto* button = new QPushButton(label);
        toolbar->addWidget(button);
        connect(button, &QPushButton::clicked, this, callback);
        return button;
    };
    addButton("New", [this] { newDocument(); });
    addButton("Open", [this] { openDocument(); });
    addButton("Save", [this] { saveDocument(); });
    addButton("Save As", [this] { saveAsDocument(); });
    m_undoButton = addButton("Undo", [this] { m_controller.undo(); });
    addButton("Insert at position", [this] { insertAtPosition(); });
    addButton("Delete range", [this] { deleteRange(); });
    addButton("Delete line", [this] { deleteLine(); });
    toolbar->addStretch();
    layout->addLayout(toolbar);

    // Row 2: search and replace
    auto* findRow = new QHBoxLayout;
    auto* searchButton = new QPushButton("Search");
    auto* replaceButton = new QPushButton("Replace");
    auto* replaceAllButton = new QPushButton("Replace all");
    findRow->addWidget(new QLabel("Find"));
    findRow->addWidget(m_searchField, 1);
    findRow->addWidget(m_caseBox);
    findRow->addWidget(searchButton);
    findRow->addWidget(m_replaceField, 1);
    findRow->addWidget(replaceButton);
    findRow->addWidget(replaceAllButton);
    layout->addLayout(findRow);

    layout->addWidget(m_editor, 1);
    layout->addWidget(m_resultsList);
    setCentralWidget(central);

    // Status bar: message on the left, state and counts on the right
    m_modifiedLabel = new QLabel;
    m_countLabel = new QLabel;
    statusBar()->addPermanentWidget(m_modifiedLabel);
    statusBar()->addPermanentWidget(m_countLabel);

    connect(searchButton, &QPushButton::clicked, this, [this] { searchText(); });
    connect(m_searchField, &QLineEdit::returnPressed, this, [this] { searchText(); });
    connect(replaceButton, &QPushButton::clicked, this, [this] { replaceFirst(); });
    connect(replaceAllButton, &QPushButton::clicked, this, [this] { replaceAll(); });
    connect(m_resultsList, &QListWidget::currentRowChanged, this,
            [this](int row) { goToMatch(row); });
    connect(m_editor, &QPlainTextEdit::textChanged, this, [this] { onEditorTextChanged(); });

    // Keyboard shortcuts. (Ctrl+Z is handled in eventFilter().)
    new QShortcut(QKeySequence::New, this, [this] { newDocument(); });
    new QShortcut(QKeySequence::Open, this, [this] { openDocument(); });
    new QShortcut(QKeySequence::Save, this, [this] { saveDocument(); });
    new QShortcut(QKeySequence::Find, this, [this] {
        m_searchField->setFocus();
        m_searchField->selectAll();
    });
}

// Connects the controller's signals to the window.
void MainWindow::connectController()
{
    connect(&m_controller, &TextEditorController::documentChanged,
            this, &MainWindow::onDocumentChanged);
    connect(&m_controller, &TextEditorController::fileNameChanged,
            this, &MainWindow::updateTitle);
    connect(&m_controller, &TextEditorController::modifiedChanged,
            this, [this] { updateTitle(); updateStatusLabels(); });
    connect(&m_controller, &TextEditorController::undoAvailabilityChanged,
            this, [this] { m_undoButton->setEnabled(m_controller.canUndo()); });
    connect(&m_controller, &TextEditorController::errorOccurred,
            this, &MainWindow::showError);
    connect(&m_controller, &TextEditorController::statusMessage,
            this, [this](const QString& message) { statusBar()->showMessage(message); });

    m_undoButton->setEnabled(m_controller.canUndo());
}

// ---------------------------------------------------------------------------
// File actions
// ---------------------------------------------------------------------------

void MainWindow::newDocument()
{
    if (!maybeSave())
        return;
    m_controller.newDocument();
    m_editor->moveCursor(QTextCursor::Start);
}

void MainWindow::openDocument()
{
    const QString path = QFileDialog::getOpenFileName(
        this, "Open a text document", QString(), TextFilter);
    if (path.isEmpty() || !maybeSave())
        return;
    if (m_controller.openFile(path))
        m_editor->moveCursor(QTextCursor::Start);
}

bool MainWindow::saveDocument()
{
    if (m_controller.fileName().isEmpty())
        return saveAsDocument();
    return m_controller.saveFile();
}

bool MainWindow::saveAsDocument()
{
    const QString path = QFileDialog::getSaveFileName(
        this, "Save text document", QString(), TextFilter);
    if (path.isEmpty())
        return false;
    return m_controller.saveFileAs(path);
}

// Asks what to do with unsaved changes. Returns false if the user cancels.
bool MainWindow::maybeSave()
{
    if (!m_controller.modified())
        return true;

    const QMessageBox::StandardButton answer = QMessageBox::warning(
        this, "Unsaved changes",
        "This document has unsaved changes. What would you like to do?",
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);

    if (answer == QMessageBox::Save)
        return saveDocument();
    return answer == QMessageBox::Discard;
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    if (maybeSave())
        event->accept();
    else
        event->ignore();
}

// ---------------------------------------------------------------------------
// Position-based editing (the window shows 1-based numbers, the document
// uses 0-based numbers, so every value is reduced by 1 before the call)
// ---------------------------------------------------------------------------

void MainWindow::insertAtPosition()
{
    const int cursorLine = m_editor->textCursor().blockNumber() + 1;
    const int cursorColumn = m_editor->textCursor().columnNumber() + 1;

    bool ok = false;
    const int line = QInputDialog::getInt(
        this, "Insert text", "Line number (starts at 1):",
        cursorLine, 1, m_controller.lineCount(), 1, &ok);
    if (!ok)
        return;

    const int column = QInputDialog::getInt(
        this, "Insert text", "Column number (starts at 1):",
        line == cursorLine ? cursorColumn : 1, 1, MaxColumn, 1, &ok);
    if (!ok)
        return;

    const QString value = QInputDialog::getMultiLineText(
        this, "Insert text", "Text to insert:", QString(), &ok);
    if (!ok)
        return;

    m_controller.insertText(line - 1, column - 1, value);
}

void MainWindow::deleteRange()
{
    const int lines = m_controller.lineCount();
    bool ok = false;

    const int startLine = QInputDialog::getInt(
        this, "Delete range", "Start line (starts at 1):", 1, 1, lines, 1, &ok);
    if (!ok)
        return;
    const int startColumn = QInputDialog::getInt(
        this, "Delete range", "Start column (starts at 1):", 1, 1, MaxColumn, 1, &ok);
    if (!ok)
        return;
    const int endLine = QInputDialog::getInt(
        this, "Delete range", "End line (starts at 1):", startLine, 1, lines, 1, &ok);
    if (!ok)
        return;
    const int endColumn = QInputDialog::getInt(
        this, "Delete range", "End column (this character is NOT deleted):",
        startColumn, 1, MaxColumn, 1, &ok);
    if (!ok)
        return;

    m_controller.deleteRange(startLine - 1, startColumn - 1, endLine - 1, endColumn - 1);
}

void MainWindow::deleteLine()
{
    bool ok = false;
    const int line = QInputDialog::getInt(
        this, "Delete a line", "Line number (starts at 1):",
        m_editor->textCursor().blockNumber() + 1, 1, m_controller.lineCount(), 1, &ok);
    if (!ok)
        return;

    m_controller.deleteLine(line - 1);
}

// ---------------------------------------------------------------------------
// Search and replace
// ---------------------------------------------------------------------------

void MainWindow::searchText()
{
    m_matches = m_controller.search(m_searchField->text(), m_caseBox->isChecked());
    m_lastQueryLength = m_searchField->text().size();

    m_resultsList->clear();
    for (const SearchMatch& match : m_matches)
        m_resultsList->addItem(QString("Line %1, Column %2").arg(match.line).arg(match.column));
    m_resultsList->setVisible(!m_matches.isEmpty());

    highlightMatches();
}

void MainWindow::replaceFirst()
{
    // If a search result is selected in the results list, replace that
    // occurrence (row 0 = first occurrence). Otherwise replace the first one.
    const int row = m_resultsList->currentRow();
    const bool resultSelected = m_resultsList->isVisible() && row >= 0 &&
                                row < m_matches.size() &&
                                m_searchField->text().size() == m_lastQueryLength;

    if (resultSelected)
        m_controller.replaceOccurrence(m_searchField->text(), m_replaceField->text(),
                                       row + 1, m_caseBox->isChecked());
    else
        m_controller.replaceFirst(m_searchField->text(), m_replaceField->text(),
                                  m_caseBox->isChecked());
}

void MainWindow::replaceAll()
{
    m_controller.replaceAll(m_searchField->text(), m_replaceField->text(),
                            m_caseBox->isChecked());
}

// Selects one search result inside the editor.
void MainWindow::goToMatch(int row)
{
    if (row < 0 || row >= m_matches.size())
        return;

    const int start = m_matches.at(row).offset;
    QTextCursor cursor(m_editor->document());
    cursor.setPosition(start);
    cursor.setPosition(start + m_lastQueryLength, QTextCursor::KeepAnchor);
    m_editor->setTextCursor(cursor);
    m_editor->setFocus();
}

// Marks every KMP match in yellow.
void MainWindow::highlightMatches()
{
    QTextCharFormat format;
    format.setBackground(QColor(255, 235, 59));
    format.setForeground(QColor(Qt::black));

    QList<QTextEdit::ExtraSelection> selections;
    for (const SearchMatch& match : m_matches) {
        QTextEdit::ExtraSelection selection;
        selection.cursor = QTextCursor(m_editor->document());
        selection.cursor.setPosition(match.offset);
        selection.cursor.setPosition(match.offset + m_lastQueryLength,
                                     QTextCursor::KeepAnchor);
        selection.format = format;
        selections.append(selection);
    }
    m_editor->setExtraSelections(selections);
}

void MainWindow::clearSearchResults()
{
    m_matches.clear();
    m_resultsList->clear();
    m_resultsList->hide();
    m_editor->setExtraSelections({});
}

// ---------------------------------------------------------------------------
// Keeping the editor and the document in sync
// ---------------------------------------------------------------------------

// The user typed: send the new text to the document.
void MainWindow::onEditorTextChanged()
{
    if (m_syncingEditor)
        return;
    m_controller.setText(m_editor->toPlainText());
}

// The document changed (typing, undo, replace, open...): show it in the editor.
void MainWindow::onDocumentChanged()
{
    const QString text = m_controller.text();

    if (m_editor->toPlainText() != text) {
        const int oldPosition = m_editor->textCursor().position();

        m_syncingEditor = true;
        m_editor->setPlainText(text);
        m_syncingEditor = false;

        QTextCursor cursor(m_editor->document());
        cursor.setPosition(qMin(oldPosition, int(text.size())));
        m_editor->setTextCursor(cursor);
    }

    clearSearchResults();
    updateStatusLabels();
}

// Ctrl+Z inside the editor must use our UndoStack.
bool MainWindow::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_editor && event->type() == QEvent::KeyPress) {
        auto* keyEvent = static_cast<QKeyEvent*>(event);
        if (keyEvent->matches(QKeySequence::Undo)) {
            m_controller.undo();
            return true;
        }
    }
    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::updateTitle()
{
    const QString name = m_controller.fileName().isEmpty()
        ? QString("Untitled")
        : QFileInfo(m_controller.fileName()).fileName();

    setWindowTitle(name + "[*] - Text Editor");   // [*] shows a star when modified
    setWindowModified(m_controller.modified());
}

void MainWindow::updateStatusLabels()
{
    m_modifiedLabel->setText(m_controller.modified() ? "Unsaved changes"
                                                     : "All changes saved");
    m_countLabel->setText(QString("%1 lines  |  %2 characters")
                              .arg(m_controller.lineCount())
                              .arg(m_controller.characterCount()));
}

void MainWindow::showError(const QString& message)
{
    QMessageBox::warning(this, "Something went wrong", message);
}
