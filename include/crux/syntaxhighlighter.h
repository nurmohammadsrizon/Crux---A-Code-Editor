#pragma once

#include <QSyntaxHighlighter>
#include <QTextCharFormat>
#include <QRegularExpression>
#include <QVector>

namespace crux {

class SyntaxHighlighter final : public QSyntaxHighlighter {
public:
    explicit SyntaxHighlighter(QTextDocument *document);
    void setFileName(const QString &fileName);

protected:
    void highlightBlock(const QString &text) override;

private:
    struct Rule { QRegularExpression pattern; QTextCharFormat format; };
    QVector<Rule> rules;
    QString language;
    QTextCharFormat keywordFormat, typeFormat, stringFormat, commentFormat;
    QTextCharFormat numberFormat, functionFormat, keyFormat, tagFormat;
};

} // namespace crux
