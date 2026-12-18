#pragma once

#include <QWidget>

class QLineEdit;
class QProcess;
class QTextEdit;

namespace crux {

class TerminalWidget final : public QWidget {
public:
    explicit TerminalWidget(const QString &workingDirectory, QWidget *parent = nullptr);
    ~TerminalWidget() override;

    QTextEdit *outputView() const;
    void appendOutput(const QString &text);
    void setWorkingDirectory(const QString &workingDirectory);

private:
    QTextEdit *output = nullptr;
    QLineEdit *commandInput = nullptr;
    QProcess *shell = nullptr;

    void submitCommand();
    void startShell();
};

} // namespace crux
