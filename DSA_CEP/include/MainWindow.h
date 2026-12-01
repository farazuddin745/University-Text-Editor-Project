#pragma once

#include <QMainWindow>
#include <QVector>

#include "TextEditorController.h"

class QCheckBox;
class QCloseEvent;
class QEvent;
class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QPushButton;

// The window (user interface only). All document logic lives in
// TextEditorController and the modules behind it.
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

protected:
    void closeEvent(QCloseEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    // Building the window
    void buildUi();
    void connectController();

    // Actions behind the buttons
    void newDocument();
    void openDocument();
    bool saveDocument();
    bool saveAsDocument();
    void insertAtPosition();
    void deleteRange();
    void deleteLine();
    void searchText();
    void replaceFirst();
    void replaceAll();
    void goToMatch(int row);

    // Keeping the window and the controller in sync
    bool maybeSave();
    void onEditorTextChanged();
    void onDocumentChanged();
    void updateTitle();
    void updateStatusLabels();
    void showError(const QString& message);
    void clearSearchResults();
    void highlightMatches();

    TextEditorController m_controller;

    QPlainTextEdit* m_editor = nullptr;
    QLineEdit* m_searchField = nullptr;
    QLineEdit* m_replaceField = nullptr;
    QCheckBox* m_caseBox = nullptr;
    QPushButton* m_undoButton = nullptr;
    QListWidget* m_resultsList = nullptr;
    QLabel* m_modifiedLabel = nullptr;
    QLabel* m_countLabel = nullptr;

    QVector<SearchMatch> m_matches;
    int m_lastQueryLength = 0;
    bool m_syncingEditor = false;
};
