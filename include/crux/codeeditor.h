#pragma once

#include <QPlainTextEdit>
#include <QVector>

class QPaintEvent;
class QKeyEvent;
class QWheelEvent;

namespace crux {

class SyntaxHighlighter;

class CodeEditor final : public QPlainTextEdit {
public:
    explicit CodeEditor(QWidget *parent = nullptr);
    int lineAreaWidth() const;
    void lineAreaPaint(QPaintEvent *event);
    void setLanguageForFile(const QString &fileName);

protected:
    void resizeEvent(QResizeEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private:
    struct BracketConnection {
        int opening;
        int closing;
        int depth;
        int openingLine;
        int closingLine;
        QChar bracket;
    };
    QWidget *lineArea = nullptr;
    SyntaxHighlighter *highlighter = nullptr;
    QString fileExtension;
    QVector<BracketConnection> bracketConnections;
    int activeBracketOpening = -1;
    int editorPointSize = 11;
    void updateMargins();
    void highlightCurrentLine();
    bool expandFunctionSnippet();
    void indentSelection(bool outdent = false);
    void setEditorPointSize(int pointSize);
    void updateBracketConnections();
    void updateActiveBracket();
};

} // namespace crux
