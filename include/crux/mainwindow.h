#pragma once

#include <QMainWindow>
#include <QPointer>
#include <QString>

class QCloseEvent;
class QFileSystemModel;
class QLabel;
class QProcess;
class QTabWidget;
class QTextEdit;
class QTreeView;
class QToolButton;
class QTimer;

namespace crux {
class CodeEditor;
class CrtOverlay;

class MainWindow final : public QMainWindow {
public:
    explicit MainWindow(const QString &initialWorkspace = QString(),
                        const QString &initialFile = QString());
protected:
    void closeEvent(QCloseEvent *event) override;
private:
    QTabWidget *tabs = nullptr;
    QTabWidget *terminalTabs = nullptr;
    QTreeView *tree = nullptr;
    QFileSystemModel *model = nullptr;
    QTextEdit *output = nullptr;
    QPointer<QTextEdit> runOutput;
    QLabel *fileStatus = nullptr;
    QLabel *cursorStatus = nullptr;
    QLabel *clockStatus = nullptr;
    CrtOverlay *crtOverlay = nullptr;
    QTimer *clockTimer = nullptr;
    QLabel *rootLabel = nullptr;
    QProcess *process = nullptr;
    QString projectRoot;
    QString runBinary;
    QString runWorkingDirectory;
    bool buildingCpp = false;
    int terminalCount = 0;
    CodeEditor *currentEditor() const;
    QString filePath(QWidget *editor) const;
    void buildUi();
    void createActions();
    QToolButton *button(const QString &text, const QString &name);
    void addEditor(const QString &path, const QString &text);
    void createTerminal();
    void openStarter();
    void newFile();
    void openWorkspaceDialog();
    void setWorkspace(const QString &folder);
    void updateWorkspaceDisplay();
    void openDialog();
    void openFile(const QString &path);
    bool saveFile(CodeEditor *editor = nullptr);
    bool confirmCloseEditor(int index);
    bool confirmCloseAll();
    void updateEditorTab(CodeEditor *editor);
    void updateStatus();
    void showTreeContextMenu(const QPoint &position);
    void createFileIn(const QString &directory);
    void createFolderIn(const QString &directory);
    void runFile();
    void launchProcess(const QString &program, const QStringList &arguments,
                       const QString &workingDirectory);
    void appendOutput(const QString &text);
    void stopProcess();
};
} // namespace crux
