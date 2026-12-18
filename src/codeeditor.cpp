#include "crux/codeeditor.h"

#include "crux/syntaxhighlighter.h"
#include "crux/theme.h"

#include <QFontDatabase>
#include <QKeyEvent>
#include <QPainter>
#include <QPaintEvent>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextEdit>
#include <QTextFormat>
#include <QWheelEvent>
#include <QFileInfo>
#include <QRegularExpression>
#include <limits>

namespace crux {
namespace {
QColor bracketColor(int depth) {
    const QColor colors[] = {Theme::primary(), Theme::secondary(), Theme::warning(),
        Theme::syntaxKeyword(), Theme::error(), Theme::syntaxType()};
    return colors[depth % (sizeof(colors) / sizeof(colors[0]))];
}

class LineNumberArea final : public QWidget {
public:
    LineNumberArea(QWidget *parent, CodeEditor *editor) : QWidget(parent), codeEditor(editor) {}
    QSize sizeHint() const override { return QSize(codeEditor->lineAreaWidth(), 0); }
protected:
    void paintEvent(QPaintEvent *event) override { codeEditor->lineAreaPaint(event); }
private:
    CodeEditor *codeEditor;
};
}

CodeEditor::CodeEditor(QWidget *parent) : QPlainTextEdit(parent) {
    setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    setEditorPointSize(editorPointSize);
    highlighter = new SyntaxHighlighter(document());
    connect(this, &QPlainTextEdit::blockCountChanged, this, [this] { updateMargins(); });
    connect(this, &QPlainTextEdit::updateRequest, this, [this](const QRect &rect, int dy) {
        if (dy) lineArea->scroll(0, dy);
        else lineArea->update(0, rect.y(), lineArea->width(), rect.height());
        if (rect.contains(viewport()->rect())) updateMargins();
    });
    connect(this, &QPlainTextEdit::cursorPositionChanged, this, [this] { highlightCurrentLine(); });
    connect(this, &QPlainTextEdit::textChanged, this, [this] { updateBracketConnections(); });
    lineArea = new LineNumberArea(this, this);
    lineArea->setObjectName("lineArea"); updateMargins(); highlightCurrentLine();
}

int CodeEditor::lineAreaWidth() const { return 48; }
void CodeEditor::setLanguageForFile(const QString &fileName) {
    fileExtension = QFileInfo(fileName).suffix().toLower();
    highlighter->setFileName(fileName);
    updateBracketConnections();
}

void CodeEditor::updateBracketConnections() {
    bracketConnections.clear();
    struct OpenBracket { int position; int line; QChar bracket; };
    QVector<OpenBracket> open;
    const QString text = toPlainText();
    QChar quote;
    bool escaped = false;
    bool lineComment = false;
    bool blockComment = false;
    const bool hashComments = fileExtension == "py" || fileExtension == "pyw" ||
                              fileExtension == "sh" || fileExtension == "bash";
    const QString opens = "([{";
    const QString closes = ")]}";
    int lineNumber = 0;
    for (int i = 0; i < text.size(); ++i) {
        const QChar ch = text.at(i);
        const QChar next = i + 1 < text.size() ? text.at(i + 1) : QChar();
        const int currentLine = lineNumber;
        if (ch == '\n') ++lineNumber;
        if (lineComment) {
            if (ch == '\n') lineComment = false;
            continue;
        }
        if (blockComment) {
            if (ch == '*' && next == '/') { blockComment = false; ++i; }
            continue;
        }
        if (!quote.isNull()) {
            if (escaped) escaped = false;
            else if (ch == '\\') escaped = true;
            else if (ch == quote) quote = QChar();
            continue;
        }
        if (ch == '"' || ch == '\'' || ch == QChar(96)) { quote = ch; continue; }
        if (hashComments && ch == '#') { lineComment = true; continue; }
        if (ch == '/' && next == '/') { lineComment = true; ++i; continue; }
        if (ch == '/' && next == '*') { blockComment = true; ++i; continue; }
        const int openIndex = opens.indexOf(ch);
        if (openIndex >= 0) {
            open.append({i, currentLine, ch});
            continue;
        }
        const int closeIndex = closes.indexOf(ch);
        if (closeIndex >= 0 && !open.isEmpty() &&
            open.last().bracket == opens.at(closeIndex)) {
            const OpenBracket entry = open.takeLast();
            bracketConnections.append({entry.position, i, static_cast<int>(open.size()),
                                       entry.line, currentLine, entry.bracket});
        }
    }
    highlightCurrentLine();
}

void CodeEditor::updateActiveBracket() {
    const int position = textCursor().position();
    int bestSpan = std::numeric_limits<int>::max();
    activeBracketOpening = -1;
    for (const BracketConnection &connection : bracketConnections) {
        if (position >= connection.opening && position <= connection.closing) {
            const int span = connection.closing - connection.opening;
            if (span < bestSpan) {
                bestSpan = span;
                activeBracketOpening = connection.opening;
            }
        }
    }
    viewport()->update();
}

void CodeEditor::paintEvent(QPaintEvent *event) {
    QPlainTextEdit::paintEvent(event);
    QPainter painter(viewport());
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setClipRect(viewport()->rect());
    for (const BracketConnection &connection : bracketConnections) {
        if (connection.openingLine != connection.closingLine) continue;
        QTextCursor openCursor(document());
        openCursor.setPosition(connection.opening);
        QTextCursor closeCursor(document());
        closeCursor.setPosition(connection.closing);
        const QRect openRect = cursorRect(openCursor);
        const QRect closeRect = cursorRect(closeCursor);
        const bool active = connection.opening == activeBracketOpening;
        QColor color = bracketColor(connection.depth);
        color.setAlpha(active ? 220 : 75);
        painter.setPen(QPen(color, active ? 1.6 : 1.0));
        const qreal startX = openRect.right() - 1;
        const qreal endX = closeRect.left() + 1;
        const qreal y = openRect.bottom() - (active ? 1 : 2);
        if (endX > startX)
            painter.drawLine(QPointF(startX, y), QPointF(endX, y));
    }
}

void CodeEditor::setEditorPointSize(int pointSize) {
    editorPointSize = qBound(7, pointSize, 36);
    QFont f = font();
    f.setPointSize(editorPointSize);
    setFont(f);
    setTabStopDistance(4 * QFontMetricsF(font()).horizontalAdvance(' '));
}

bool CodeEditor::expandFunctionSnippet() {
    QTextCursor cursor = textCursor();
    if (cursor.hasSelection()) return false;
    const QString left = cursor.block().text().left(cursor.positionInBlock());
    const auto match = QRegularExpression("([A-Za-z_][A-Za-z0-9_]*)$").match(left);
    if (!match.hasMatch()) return false;
    const QString trigger = match.captured(1);
    if (!left.left(match.capturedStart()).trimmed().isEmpty()) return false;
    QString replacement, selectionText;
    int cursorOffset = -1;
    const bool cpp = fileExtension == "cpp" || fileExtension == "cc" ||
                     fileExtension == "cxx" || fileExtension == "hpp" ||
                     fileExtension == "h";
    if (cpp && trigger == "main") {
        replacement = "int main() {\n    \n}\n";
        cursorOffset = replacement.indexOf("    ") + 4;
    } else if (cpp && trigger == "class") {
        replacement = "class ClassName {\npublic:\n    \n};";
        selectionText = "ClassName";
    } else if ((fileExtension == "py" || fileExtension == "pyw") && trigger == "def") {
        replacement = "def function_name():\n    ";
        selectionText = "function_name";
    } else if ((fileExtension == "js" || fileExtension == "jsx" ||
                fileExtension == "ts" || fileExtension == "tsx") && trigger == "function") {
        replacement = "function functionName() {\n    \n}";
        selectionText = "functionName";
    } else if (fileExtension == "rs" && trigger == "fn") {
        replacement = "fn function_name() {\n    \n}";
        selectionText = "function_name";
    } else if (fileExtension == "go" && trigger == "func") {
        replacement = "func functionName() {\n\t\n}";
        selectionText = "functionName";
    } else {
        return false;
    }
    cursor.movePosition(QTextCursor::Left, QTextCursor::KeepAnchor, trigger.size());
    const int start = cursor.selectionStart();
    cursor.insertText(replacement);
    if (!selectionText.isEmpty()) {
        const int nameStart = start + replacement.indexOf(selectionText);
        cursor.setPosition(nameStart);
        cursor.setPosition(nameStart + selectionText.size(), QTextCursor::KeepAnchor);
    } else {
        cursor.setPosition(start + cursorOffset);
    }
    setTextCursor(cursor);
    return true;
}

void CodeEditor::indentSelection(bool outdent) {
    QTextCursor cursor = textCursor();
    if (!cursor.hasSelection()) {
        if (outdent) {
            const QString line = cursor.block().text();
            const int position = cursor.positionInBlock();
            if (position > 0 && line.left(position).endsWith('\t')) {
                cursor.deletePreviousChar();
            } else {
                int count = 0;
                while (count < 4 && position - count > 0 && line.at(position - count - 1) == ' ')
                    ++count;
                if (count) {
                    cursor.movePosition(QTextCursor::Left, QTextCursor::KeepAnchor, count);
                    cursor.removeSelectedText();
                }
            }
        } else {
            cursor.insertText("    ");
        }
        setTextCursor(cursor);
        return;
    }

    const int originalStart = cursor.selectionStart();
    const int originalEnd = cursor.selectionEnd();
    QTextBlock first = document()->findBlock(originalStart);
    QTextBlock last = document()->findBlock(originalEnd);
    if (originalEnd > originalStart && last.position() == originalEnd)
        last = last.previous();
    int changedLines = 0;
    QTextCursor edit(document());
    edit.beginEditBlock();
    for (QTextBlock block = first; block.isValid() && block.position() <= last.position(); block = block.next()) {
        edit.setPosition(block.position());
        if (outdent) {
            const QString text = block.text();
            int count = text.startsWith('\t') ? 1 : 0;
            while (!count && count < 4 && count < text.size() && text.at(count) == ' ') ++count;
            if (count) {
                edit.movePosition(QTextCursor::Right, QTextCursor::KeepAnchor, count);
                edit.removeSelectedText();
                ++changedLines;
            }
        } else {
            edit.insertText("    ");
            ++changedLines;
        }
    }
    edit.endEditBlock();
    cursor = textCursor();
    cursor.setPosition(originalStart + (outdent ? 0 : 4));
    cursor.setPosition(originalEnd + (outdent ? 0 : changedLines * 4), QTextCursor::KeepAnchor);
    setTextCursor(cursor);
}

void CodeEditor::keyPressEvent(QKeyEvent *event) {
    if ((event->key() == Qt::Key_Tab || event->key() == Qt::Key_Backtab) &&
        !(event->modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier))) {
        if (event->key() == Qt::Key_Tab && expandFunctionSnippet()) return;
        indentSelection(event->key() == Qt::Key_Backtab ||
                        (event->modifiers() & Qt::ShiftModifier));
        return;
    }
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        QTextCursor cursor = textCursor();
        const QString line = cursor.block().text();
        const QString before = line.left(cursor.positionInBlock());
        const QString after = line.mid(cursor.positionInBlock());
        const QString indent = before.left(before.size() - before.trimmed().size());
        const QString trimmedBefore = before.trimmed();
        const QString trimmedAfter = after.trimmed();
        const bool betweenPair = (trimmedBefore.endsWith('{') && trimmedAfter.startsWith('}')) ||
                                 (trimmedBefore.endsWith('[') && trimmedAfter.startsWith(']')) ||
                                 (trimmedBefore.endsWith('(') && trimmedAfter.startsWith(')'));
        const bool opensBlock = trimmedBefore.endsWith('{') || trimmedBefore.endsWith(':');
        if (betweenPair) {
            cursor.insertText("\n" + indent + "    \n" + indent);
            cursor.movePosition(QTextCursor::Up);
            cursor.movePosition(QTextCursor::EndOfLine);
        } else {
            cursor.insertText("\n" + indent + (opensBlock ? "    " : ""));
        }
        setTextCursor(cursor);
        return;
    }
    if (event->key() == Qt::Key_Backspace && !textCursor().hasSelection()) {
        QTextCursor cursor = textCursor();
        const QString linePrefix = cursor.block().text().left(cursor.positionInBlock());
        if (!linePrefix.trimmed().size() && !linePrefix.isEmpty()) {
            int removeCount = 0;
            if (linePrefix.endsWith('\t')) {
                removeCount = 1;
            } else {
                int spaces = 0;
                while (spaces < linePrefix.size() && linePrefix.at(linePrefix.size() - spaces - 1) == ' ')
                    ++spaces;
                if (spaces) {
                    const int column = linePrefix.size();
                    removeCount = qMin(spaces, 4 - (column % 4));
                }
            }
            if (removeCount) {
                cursor.movePosition(QTextCursor::Left, QTextCursor::KeepAnchor, removeCount);
                cursor.removeSelectedText();
                setTextCursor(cursor);
                return;
            }
        }
        const QString pairs = "()[]{}";
        if (cursor.positionInBlock() > 0 && cursor.position() < document()->characterCount() - 1) {
            const QChar before = document()->characterAt(cursor.position() - 1);
            const QChar after = document()->characterAt(cursor.position());
            const int pairIndex = pairs.indexOf(before);
            const bool pairedQuote = (before == '"' || before == '\'' || before == QChar(96)) &&
                                     before == after;
            const bool pairedBracket = pairIndex >= 0 && pairIndex % 2 == 0 &&
                                       pairs.at(pairIndex + 1) == after;
            if (pairedQuote || pairedBracket) {
                cursor.movePosition(QTextCursor::Right, QTextCursor::KeepAnchor, 1);
                cursor.deletePreviousChar();
                cursor.deleteChar();
                return;
            }
        }
    }
    if (!event->text().isEmpty() && event->text().size() == 1) {
        const QChar typed = event->text().at(0);
        const QString openings = "([{";
        const QString closings = ")]}";
        const bool isQuote = typed == '"' || typed == '\'' || typed == QChar(96);
        const QString closeByOpen = ")]}";
        QTextCursor cursor = textCursor();
        if ((closings.contains(typed) || isQuote) && !cursor.hasSelection() &&
            cursor.position() < document()->characterCount() - 1 &&
            document()->characterAt(cursor.position()) == typed) {
            cursor.movePosition(QTextCursor::Right);
            setTextCursor(cursor);
            return;
        }
        if (openings.contains(typed) || isQuote) {
            const QChar closing = openings.contains(typed)
                                      ? closeByOpen.at(openings.indexOf(typed)) : typed;
            if (cursor.hasSelection()) {
                const int start = cursor.selectionStart();
                const QString selected = cursor.selectedText();
                cursor.insertText(QString(typed) + selected + closing);
                cursor.setPosition(start + 1);
                cursor.setPosition(start + 1 + selected.size(), QTextCursor::KeepAnchor);
            } else {
                cursor.insertText(QString(typed) + closing);
                cursor.movePosition(QTextCursor::Left);
            }
            setTextCursor(cursor);
            return;
        }
    }
    QPlainTextEdit::keyPressEvent(event);
}

void CodeEditor::wheelEvent(QWheelEvent *event) {
    if (event->modifiers() & Qt::ControlModifier) {
        const int delta = event->angleDelta().y();
        if (delta > 0) setEditorPointSize(editorPointSize + 1);
        else if (delta < 0) setEditorPointSize(editorPointSize - 1);
        event->accept();
        return;
    }
    QPlainTextEdit::wheelEvent(event);
}

void CodeEditor::lineAreaPaint(QPaintEvent *event) {
    QPainter painter(lineArea); painter.fillRect(event->rect(), Theme::lineGutter());
    QTextBlock block = firstVisibleBlock(); int number = block.blockNumber();
    int top = qRound(blockBoundingGeometry(block).translated(contentOffset()).top());
    int bottom = top + qRound(blockBoundingRect(block).height());
    while (block.isValid() && top <= event->rect().bottom()) {
        if (block.isVisible() && bottom >= event->rect().top()) {
            painter.setPen(block == textCursor().block() ? Theme::text() : Theme::dim());
            painter.drawText(0, top, lineArea->width() - 10, fontMetrics().height(),
                             Qt::AlignRight, QString::number(number + 1));
        }
        block = block.next(); top = bottom; bottom = top + qRound(blockBoundingRect(block).height()); ++number;
    }
}

void CodeEditor::resizeEvent(QResizeEvent *event) {
    QPlainTextEdit::resizeEvent(event);
    const QRect cr = contentsRect();
    lineArea->setGeometry(QRect(cr.left(), cr.top(), lineAreaWidth(), cr.height()));
}
void CodeEditor::updateMargins() { setViewportMargins(lineAreaWidth(), 0, 0, 0); }
void CodeEditor::highlightCurrentLine() {
    updateActiveBracket();
    QList<QTextEdit::ExtraSelection> selections;
    if (!isReadOnly()) {
        QTextEdit::ExtraSelection s; s.format.setBackground(Theme::selection());
        s.format.setProperty(QTextFormat::FullWidthSelection, true);
        s.cursor = textCursor(); s.cursor.clearSelection(); selections.append(s);
    }
    for (const BracketConnection &connection : bracketConnections) {
        QTextCharFormat format;
        QColor color = bracketColor(connection.depth);
        const bool active = connection.opening == activeBracketOpening;
        format.setForeground(color);
        format.setFontWeight(QFont::DemiBold);
        if (active) {
            color.setAlpha(70);
            format.setBackground(color);
        }
        QTextEdit::ExtraSelection opening;
        opening.cursor = QTextCursor(document());
        opening.cursor.setPosition(connection.opening);
        opening.cursor.movePosition(QTextCursor::Right, QTextCursor::KeepAnchor);
        opening.format = format;
        selections.append(opening);

        QTextEdit::ExtraSelection closing;
        closing.cursor = QTextCursor(document());
        closing.cursor.setPosition(connection.closing);
        closing.cursor.movePosition(QTextCursor::Right, QTextCursor::KeepAnchor);
        closing.format = format;
        selections.append(closing);
    }
    setExtraSelections(selections);
}

} // namespace crux
