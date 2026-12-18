#include "crux/terminalwidget.h"

#include <QDir>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QProcess>
#include <QTextCursor>
#include <QTextEdit>
#include <QVBoxLayout>

namespace crux {

TerminalWidget::TerminalWidget(const QString &workingDirectory, QWidget *parent)
    : QWidget(parent) {
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    output = new QTextEdit(this);
    output->setObjectName("terminalOutput");
    output->setReadOnly(true);
    output->setUndoRedoEnabled(false);
    output->setPlaceholderText("Type a command below, or run the active file.");
    layout->addWidget(output, 1);

    auto *inputRow = new QHBoxLayout;
    inputRow->setContentsMargins(12, 6, 12, 8);
    inputRow->setSpacing(8);
    auto *prompt = new QLabel("›");
    prompt->setObjectName("terminalPrompt");
    inputRow->addWidget(prompt);
    commandInput = new QLineEdit(this);
    commandInput->setObjectName("terminalInput");
    commandInput->setPlaceholderText("Enter a shell command…");
    commandInput->setClearButtonEnabled(false);
    inputRow->addWidget(commandInput, 1);
    layout->addLayout(inputRow);

    connect(commandInput, &QLineEdit::returnPressed, this, [this] { submitCommand(); });
    setWorkingDirectory(workingDirectory);
    startShell();
    appendOutput("Shell session ready · " + QDir::toNativeSeparators(workingDirectory));
}

TerminalWidget::~TerminalWidget() {
    if (shell && shell->state() != QProcess::NotRunning) {
        shell->terminate();
        if (!shell->waitForFinished(250)) shell->kill();
    }
}

QTextEdit *TerminalWidget::outputView() const { return output; }

void TerminalWidget::appendOutput(const QString &text) {
    output->moveCursor(QTextCursor::End);
    output->insertPlainText(text);
    if (!text.endsWith('\n')) output->insertPlainText("\n");
    output->ensureCursorVisible();
}

void TerminalWidget::setWorkingDirectory(const QString &workingDirectory) {
    if (shell) shell->setWorkingDirectory(workingDirectory);
    else if (QDir(workingDirectory).exists()) setProperty("workingDirectory", workingDirectory);
}

void TerminalWidget::startShell() {
    shell = new QProcess(this);
    QString program;
    QStringList arguments;
#ifdef Q_OS_WIN
    program = "cmd.exe";
#else
    program = qEnvironmentVariable("SHELL", "/bin/bash");
    arguments << "-s";
#endif
    const QString directory = property("workingDirectory").toString();
    if (!directory.isEmpty()) shell->setWorkingDirectory(directory);
    shell->setProcessChannelMode(QProcess::MergedChannels);
    connect(shell, &QProcess::readyRead, this, [this] {
        output->moveCursor(QTextCursor::End);
        output->insertPlainText(QString::fromLocal8Bit(shell->readAll()));
        output->ensureCursorVisible();
    });
    connect(shell, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart)
            appendOutput("Shell failed to start. Check that your shell is installed.");
    });
    shell->start(program, arguments);
}

void TerminalWidget::submitCommand() {
    const QString command = commandInput->text();
    if (command.trimmed().isEmpty()) return;
    appendOutput("› " + command);
    if (shell && shell->state() == QProcess::Running)
        shell->write((command + "\n").toLocal8Bit());
    else
        appendOutput("Shell is not running.");
    commandInput->clear();
}

} // namespace crux
