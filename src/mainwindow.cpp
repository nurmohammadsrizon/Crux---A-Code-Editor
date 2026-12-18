#include "crux/mainwindow.h"

#include "crux/codeeditor.h"
#include "crux/effects.h"
#include "crux/theme.h"
#include "crux/terminalwidget.h"

#include <QAction>
#include <QCloseEvent>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFileSystemModel>
#include <QFontDatabase>
#include <QGraphicsDropShadowEffect>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QProcess>
#include <QSaveFile>
#include <QSplitter>
#include <QTabWidget>
#include <QTextCursor>
#include <QTextEdit>
#include <QPainter>
#include <QLinearGradient>
#include <QRadialGradient>
#include <QToolButton>
#include <QVariantAnimation>
#include <QTreeView>
#include <QVBoxLayout>
#include <QTimer>
#include <QTime>
#include <QUuid>
#include <functional>

namespace crux {
namespace {

void showCyberWarning(QWidget *parent, const QString &title, const QString &message) {
    QMessageBox box(parent);
    box.setWindowTitle(title);
    box.setText(message);
    box.setIcon(QMessageBox::Warning);
    box.setStandardButtons(QMessageBox::Ok);
    box.setDefaultButton(QMessageBox::Ok);
    box.setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
    box.setStyleSheet(QString("QMessageBox{background:%1;color:%2;border:1px solid %3;} QLabel{color:%2;min-width:300px;} QPushButton{background:%4;color:%2;border:1px solid %3;padding:7px 18px;} QPushButton:hover{background:%3;}")
        .arg(Theme::background().name(), Theme::text().name(), Theme::error().name(), Theme::panel().name()));
    box.exec();
}

class AmbientTopBar final : public QWidget {
public:
    explicit AmbientTopBar(QWidget *parent = nullptr) : QWidget(parent) {
        setAttribute(Qt::WA_OpaquePaintEvent);
    }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        QLinearGradient background(0, 0, width(), height());
        background.setColorAt(0.0, Theme::panel());
        background.setColorAt(0.55, Theme::background().lighter(125));
        background.setColorAt(1.0, Theme::panel());
        painter.fillRect(rect(), background);

        QColor gridFine = Theme::primary(); gridFine.setAlpha(12);
        painter.setPen(QPen(gridFine, 1));
        for (int y = 2; y < height(); y += 4)
            painter.drawLine(0, y, width(), y);
        QColor gridBold = Theme::secondary(); gridBold.setAlpha(13);
        painter.setPen(QPen(gridBold, 1));
        for (int x = 24; x < width(); x += 44)
            painter.drawLine(x, 0, x, height());
        for (int y = 12; y < height(); y += 22)
            painter.drawLine(0, y, width(), y);

        const QPointF glowCenter(width() * 0.78, height() * 0.48);
        QRadialGradient glow(glowCenter, 230);
        QColor accentGlow = Theme::primary(); accentGlow.setAlpha(28);
        QColor accentFar = Theme::primary(); accentFar.setAlpha(12);
        glow.setColorAt(0.0, accentGlow);
        glow.setColorAt(0.48, accentFar);
        QColor noGlow = Theme::primary(); noGlow.setAlpha(0);
        glow.setColorAt(1.0, noGlow);
        painter.fillRect(rect(), glow);

        QColor glyphPrimary = Theme::primary(); glyphPrimary.setAlpha(26);
        QColor glyphSecondary = Theme::secondary(); glyphSecondary.setAlpha(24);
        QColor glyphWarning = Theme::warning(); glyphWarning.setAlpha(22);
        const QColor glyphColors[] = {glyphPrimary, glyphSecondary, glyphWarning};
        QFont glyphFont = painter.font();
        glyphFont.setFamily("monospace");
        glyphFont.setPointSize(9);
        painter.setFont(glyphFont);
        for (int i = 0; i < 12; ++i) {
            const int x = width() * 2 / 3 + i * 31;
            if (x >= width()) break;
            const int y = 8 + ((i * 19) % qMax(1, height() - 12));
            painter.setPen(glyphColors[i % 3]);
            painter.drawText(x, y, (i % 2) ? "1" : "0");
        }

        QColor particlePrimary = Theme::primary(); particlePrimary.setAlpha(100);
        QColor particleSecondary = Theme::secondary(); particleSecondary.setAlpha(90);
        QColor particleWarning = Theme::warning(); particleWarning.setAlpha(78);
        const QColor particleColors[] = {particlePrimary, particleSecondary, particleWarning};
        for (int i = 0; i < 18; ++i) {
            const qreal x = (i * 137) % qMax(1, width());
            const qreal y = 8 + ((i * 31) % qMax(1, height() - 12));
            painter.setPen(Qt::NoPen);
            QColor particleColor = particleColors[i % 3];
            painter.setBrush(particleColor);
            painter.drawEllipse(QPointF(x, y), i % 4 == 0 ? 1.7 : 1.0, i % 4 == 0 ? 1.7 : 1.0);
        }
    }
};

class NeonAccent final : public QWidget {
public:
    explicit NeonAccent(QWidget *parent = nullptr) : QWidget(parent) {
        setFixedHeight(2);
        setAttribute(Qt::WA_OpaquePaintEvent);
    }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter painter(this);
        painter.fillRect(rect(), Theme::panel());
        QLinearGradient sweep(0, 0, width(), 0);
        QColor transparentPrimary = Theme::primary(); transparentPrimary.setAlpha(0);
        QColor activePrimary = Theme::primary(); activePrimary.setAlpha(160);
        QColor activeSecondary = Theme::secondary(); activeSecondary.setAlpha(70);
        sweep.setColorAt(0.0, transparentPrimary);
        sweep.setColorAt(0.48, activePrimary);
        sweep.setColorAt(0.68, activeSecondary);
        sweep.setColorAt(1.0, transparentPrimary);
        painter.fillRect(rect(), sweep);
    }
};

class AnimatedToolButton final : public QToolButton {
public:
    explicit AnimatedToolButton(const QString &name) : buttonId(name) {
        const bool run = name == "runButton";
        accent = name == "saveButton" ? Theme::warning()
               : name == "newFolderButton" ? Theme::secondary()
                                           : Theme::primary();
        backgroundIdle = run ? Theme::primary() : Theme::panel();
        backgroundHover = run ? Theme::text() : Theme::background().lighter(150);
        foregroundIdle = run ? Theme::background() : Theme::muted();
        foregroundHover = run ? Theme::background() : accent.lighter(145);
        borderIdle = run ? Theme::primary().lighter(125) : Theme::border();
        shadow = new QGraphicsDropShadowEffect(this);
        shadow->setColor(QColor(accent.red(), accent.green(), accent.blue(), 0));
        shadow->setOffset(0, 0);
        shadow->setBlurRadius(0);
        setGraphicsEffect(shadow);
        hoverAnimation = new QVariantAnimation(this);
        hoverAnimation->setDuration(150);
        hoverAnimation->setEasingCurve(QEasingCurve::OutCubic);
        connect(hoverAnimation, &QVariantAnimation::valueChanged, this,
                [this](const QVariant &value) { applyHover(value.toReal()); });
    }
protected:
    bool event(QEvent *event) override {
        if (event->type() == QEvent::Enter || event->type() == QEvent::Leave) {
            const bool run = buttonId == "runButton";
            accent = buttonId == "saveButton" ? Theme::warning()
                   : buttonId == "newFolderButton" ? Theme::secondary() : Theme::primary();
            backgroundIdle = run ? Theme::primary() : Theme::panel();
            backgroundHover = run ? Theme::text() : Theme::background().lighter(150);
            foregroundIdle = run ? Theme::background() : Theme::muted();
            foregroundHover = run ? Theme::background() : accent.lighter(145);
            borderIdle = run ? Theme::primary().lighter(125) : Theme::border();
            hoverAnimation->stop();
            hoverAnimation->setStartValue(hoverProgress);
            hoverAnimation->setEndValue(event->type() == QEvent::Enter ? 1.0 : 0.0);
            hoverAnimation->start();
        }
        return QToolButton::event(event);
    }
private:
    QString buttonId;
    QColor accent, backgroundIdle, backgroundHover;
    QColor foregroundIdle, foregroundHover, borderIdle;
    QGraphicsDropShadowEffect *shadow = nullptr;
    QVariantAnimation *hoverAnimation = nullptr;
    qreal hoverProgress = 0;

    static QColor mix(const QColor &from, const QColor &to, qreal amount) {
        return QColor(qRound(from.red() + (to.red() - from.red()) * amount),
                      qRound(from.green() + (to.green() - from.green()) * amount),
                      qRound(from.blue() + (to.blue() - from.blue()) * amount),
                      qRound(from.alpha() + (to.alpha() - from.alpha()) * amount));
    }
    static QString cssColor(const QColor &color) {
        return QString("rgba(%1,%2,%3,%4)").arg(color.red()).arg(color.green())
            .arg(color.blue()).arg(color.alpha());
    }
    void applyHover(qreal amount) {
        hoverProgress = amount;
        shadow->setBlurRadius(12 * amount);
        shadow->setColor(QColor(accent.red(), accent.green(), accent.blue(),
                                qRound(170 * amount)));
        if (amount < 0.01) {
            setStyleSheet(QString());
            return;
        }
        const QColor background = mix(backgroundIdle, backgroundHover, amount);
        const QColor foreground = mix(foregroundIdle, foregroundHover, amount);
        const QColor border = mix(borderIdle, accent, amount);
        setStyleSheet(QString("QToolButton#%1 { background-color:%2; color:%3; border:1px solid %4; }")
            .arg(buttonId, cssColor(background), cssColor(foreground), cssColor(border)));
    }
};

} // namespace

MainWindow::MainWindow(const QString &initialWorkspace, const QString &initialFile)
    : projectRoot(QDir::currentPath()) {
    resize(1480, 920);
    setMinimumSize(1050, 680);
    buildUi();
    createActions();
    if (!initialWorkspace.isEmpty() && QFileInfo(initialWorkspace).isDir())
        setWorkspace(initialWorkspace);
    if (initialFile.isEmpty()) {
        openStarter();
    } else {
        appendOutput("CRUX workspace ready. Open a folder or create a file to begin.");
        openFile(initialFile);
    }
}

CodeEditor *MainWindow::currentEditor() const {
    return tabs && tabs->currentWidget() ? static_cast<CodeEditor *>(tabs->currentWidget()) : nullptr;
}

QString MainWindow::filePath(QWidget *editor) const {
    return editor ? editor->property("filePath").toString() : QString();
}

void MainWindow::buildUi() {
    setStyleSheet(Theme::stylesheet());

    auto *root = new QWidget;
    auto *main = new QVBoxLayout(root);
    main->setContentsMargins(0, 0, 0, 0);
    main->setSpacing(0);

    auto *bar = new AmbientTopBar;
    bar->setObjectName("topbar");
    bar->setFixedHeight(62);
    auto *barLayout = new QHBoxLayout(bar);
    barLayout->setContentsMargins(18, 0, 18, 0);
    barLayout->setSpacing(8);
    auto *mark = new QLabel("◈");
    mark->setObjectName("brandMark");
    auto *brand = new QLabel("CRUX");
    brand->setObjectName("brand");
    auto *tagline = new QLabel("DEVELOPMENT WORKSPACE");
    tagline->setObjectName("subtle");
    barLayout->addWidget(mark);
    barLayout->addWidget(brand);
    barLayout->addSpacing(12);
    barLayout->addWidget(tagline);
    barLayout->addStretch();
    auto *themeButton = button("◉  CYAN", "themeButton");
    themeButton->setToolTip("Cycle accent theme  ·  Ctrl+Shift+T");
    barLayout->addWidget(themeButton);
    auto *crtButton = button("▤  CRT: SUBTLE", "crtButton");
    crtButton->setToolTip("Cycle CRT overlay  ·  Ctrl+Shift+C");
    barLayout->addWidget(crtButton);
    auto *effectsButton = button("FX: ON", "effectsButton");
    effectsButton->setToolTip("Toggle reduced motion  ·  Ctrl+Shift+M");
    barLayout->addWidget(effectsButton);
    barLayout->addWidget(button("＋  New", "newButton"));
    barLayout->addWidget(button("▣  Open Folder", "workspaceButton"));
    barLayout->addWidget(button("↥  Open File", "openButton"));
    barLayout->addWidget(button("⬇  Save", "saveButton"));
    auto *runButton = button("▶  RUN", "runButton");
    barLayout->addWidget(runButton);
    runButton->setToolTip("Build and run the active file  ·  Ctrl+R");
    main->addWidget(bar);
    main->addWidget(new NeonAccent);

    auto *split = new QSplitter;
    split->setChildrenCollapsible(false);
    auto *side = new QWidget;
    side->setObjectName("sidebar");
    side->setMinimumWidth(205);
    side->setMaximumWidth(390);
    auto *sideLayout = new QVBoxLayout(side);
    sideLayout->setContentsMargins(0, 0, 0, 0);
    sideLayout->setSpacing(0);
    auto *explorerHeader = new QWidget;
    auto *explorerLayout = new QHBoxLayout(explorerHeader);
    explorerLayout->setContentsMargins(13, 12, 12, 6);
    auto *explorerTitle = new QLabel("EXPLORER");
    explorerTitle->setObjectName("panelTitle");
    explorerLayout->addWidget(explorerTitle);
    explorerLayout->addStretch();
    explorerLayout->addWidget(button("＋", "newFileButton"));
    explorerLayout->addWidget(button("▱", "newFolderButton"));
    sideLayout->addWidget(explorerHeader);

    rootLabel = new QLabel;
    rootLabel->setObjectName("panelTitle");
    sideLayout->addWidget(rootLabel);
    model = new QFileSystemModel(this);
    model->setFilter(QDir::AllDirs | QDir::Files | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot);
    model->setRootPath(projectRoot);
    tree = new QTreeView;
    tree->setModel(model);
    tree->setRootIndex(model->index(projectRoot));
    tree->setHeaderHidden(true);
    tree->setContextMenuPolicy(Qt::CustomContextMenu);
    tree->setAnimated(false);
    tree->setIndentation(15);
    for (int i = 1; i < 4; ++i) tree->hideColumn(i);
    sideLayout->addWidget(tree, 1);
    auto *sideFoot = new QLabel("  ◉  WORKSPACE READY");
    sideFoot->setObjectName("sideFoot");
    sideLayout->addWidget(sideFoot);

    auto *right = new QWidget;
    auto *rightLayout = new QVBoxLayout(right);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(0);
    auto *editorTerminalSplit = new QSplitter(Qt::Vertical);
    editorTerminalSplit->setChildrenCollapsible(false);
    tabs = new QTabWidget;
    tabs->setTabsClosable(true);
    tabs->setDocumentMode(true);
    tabs->setMovable(true);
    editorTerminalSplit->addWidget(tabs);

    auto *terminal = new QWidget;
    terminal->setObjectName("terminal");
    terminal->setMinimumHeight(115);
    auto *terminalLayout = new QVBoxLayout(terminal);
    terminalLayout->setContentsMargins(0, 0, 0, 0);
    terminalLayout->setSpacing(0);
    auto *terminalHeader = new QHBoxLayout;
    terminalHeader->setContentsMargins(14, 4, 12, 4);
    auto *terminalTitle = new QLabel("TERMINAL SESSIONS");
    terminalTitle->setObjectName("panelTitle");
    auto *newTerminal = button("＋ New Terminal", "newTerminalButton");
    auto *clear = button("Clear", "miniButton");
    terminalHeader->addWidget(terminalTitle);
    terminalHeader->addStretch();
    terminalHeader->addWidget(newTerminal);
    terminalHeader->addWidget(clear);
    terminalLayout->addLayout(terminalHeader);
    terminalTabs = new QTabWidget;
    terminalTabs->setTabsClosable(true);
    terminalTabs->setDocumentMode(true);
    terminalTabs->setMovable(true);
    terminalLayout->addWidget(terminalTabs, 1);
    editorTerminalSplit->addWidget(terminal);
    editorTerminalSplit->setSizes({650, 220});
    rightLayout->addWidget(editorTerminalSplit, 1);

    split->addWidget(side);
    split->addWidget(right);
    split->setSizes({265, 1215});
    main->addWidget(split, 1);

    auto *status = new QWidget;
    status->setObjectName("statusbar");
    status->setFixedHeight(29);
    auto *statusLayout = new QHBoxLayout(status);
    statusLayout->setContentsMargins(12, 0, 12, 0);
    fileStatus = new QLabel("Text  •  UTF-8");
    cursorStatus = new QLabel("Ln 1, Col 1");
    statusLayout->addWidget(fileStatus);
    statusLayout->addStretch();
    auto *link = new QLabel(QString::fromUtf8("●  LINK STABLE  ·  CRUX WORKSPACE"));
    link->setStyleSheet(QString("color:%1; letter-spacing:1px;").arg(Theme::success().name()));
    statusLayout->insertWidget(1, link);
    statusLayout->addStretch();
    statusLayout->addWidget(cursorStatus);
    clockStatus = new QLabel(QTime::currentTime().toString("HH:mm:ss"));
    statusLayout->addSpacing(18);
    statusLayout->addWidget(clockStatus);
    main->addWidget(status);
    setCentralWidget(root);
    crtOverlay = new CrtOverlay(root);
    crtOverlay->setGeometry(root->rect());
    crtOverlay->show();
    crtOverlay->raise();
    clockTimer = new QTimer(this);
    clockTimer->setInterval(1000);
    connect(clockTimer, &QTimer::timeout, this, [this] {
        if (clockStatus) clockStatus->setText(QTime::currentTime().toString("HH:mm:ss"));
    });
    clockTimer->start();
    connect(themeButton, &QToolButton::clicked, this, [this, themeButton] {
        Theme::nextAccent(); setStyleSheet(Theme::stylesheet());
        themeButton->setText(QString::fromUtf8("◉  ") + Theme::accentName());
        if (crtOverlay) crtOverlay->update();
        if (auto *topbar = findChild<AmbientTopBar *>("topbar")) topbar->update();
        for (CodeEditor *editor : findChildren<CodeEditor *>()) editor->setLanguageForFile(filePath(editor));
        for (QWidget *widget : findChildren<QWidget *>()) widget->update();
    });
    connect(crtButton, &QToolButton::clicked, this, [this, crtButton] {
        if (crtOverlay) { crtOverlay->cycleLevel(); crtButton->setText("▤  CRT: " + crtOverlay->levelName()); }
    });
    connect(effectsButton, &QToolButton::clicked, this, [this, effectsButton] {
        if (!crtOverlay) return;
        const bool reduce = !crtOverlay->reducedMotion();
        crtOverlay->setReducedMotion(reduce);
        effectsButton->setText(reduce ? "FX: REDUCED" : "FX: ON");
    });

    connect(tree, &QTreeView::doubleClicked, this, [this](const QModelIndex &index) {
        if (!model->isDir(index)) openFile(model->filePath(index));
    });
    connect(tree, &QTreeView::customContextMenuRequested, this,
            [this](const QPoint &position) { showTreeContextMenu(position); });
    connect(tabs, &QTabWidget::tabCloseRequested, this, [this](int index) {
        if (confirmCloseEditor(index)) tabs->removeTab(index);
    });
    connect(tabs, &QTabWidget::currentChanged, this, [this] { updateStatus(); });
    connect(clear, &QToolButton::clicked, this, [this] { if (output) output->clear(); });
    connect(newTerminal, &QToolButton::clicked, this, [this] { createTerminal(); });
    connect(terminalTabs, &QTabWidget::currentChanged, this, [this](int index) {
        auto *session = index >= 0 ? static_cast<TerminalWidget *>(terminalTabs->widget(index)) : nullptr;
        output = session ? session->outputView() : nullptr;
    });
    connect(terminalTabs, &QTabWidget::tabCloseRequested, this, [this](int index) {
        if (terminalTabs->count() <= 1) return;
        auto *session = static_cast<TerminalWidget *>(terminalTabs->widget(index));
        if (runOutput == session->outputView()) stopProcess();
        terminalTabs->removeTab(index);
        session->deleteLater();
        const int current = terminalTabs->currentIndex();
        auto *active = current >= 0 ? static_cast<TerminalWidget *>(terminalTabs->widget(current)) : nullptr;
        output = active ? active->outputView() : nullptr;
    });
    connect(findChild<QToolButton *>("newButton"), &QToolButton::clicked, this, [this] { newFile(); });
    connect(findChild<QToolButton *>("newFileButton"), &QToolButton::clicked, this,
            [this] { createFileIn(projectRoot); });
    connect(findChild<QToolButton *>("newFolderButton"), &QToolButton::clicked, this,
            [this] { createFolderIn(projectRoot); });
    connect(findChild<QToolButton *>("workspaceButton"), &QToolButton::clicked, this,
            [this] { openWorkspaceDialog(); });
    connect(findChild<QToolButton *>("openButton"), &QToolButton::clicked, this, [this] { openDialog(); });
    connect(findChild<QToolButton *>("saveButton"), &QToolButton::clicked, this,
            [this] { saveFile(); });
    connect(findChild<QToolButton *>("runButton"), &QToolButton::clicked, this,
            [this] { runFile(); });
    createTerminal();
    updateWorkspaceDisplay();
    auto *boot = new BootSplash(root);
    QTimer::singleShot(0, boot, [boot] { boot->start(); });
}

QToolButton *MainWindow::button(const QString &text, const QString &name) {
    auto *toolButton = new AnimatedToolButton(name);
    toolButton->setText(text);
    toolButton->setObjectName(name);
    toolButton->setCursor(Qt::PointingHandCursor);
    return toolButton;
}

void MainWindow::createTerminal() {
    auto *session = new TerminalWidget(projectRoot, terminalTabs);
    const int index = terminalTabs->addTab(session, "Terminal " + QString::number(++terminalCount));
    terminalTabs->setCurrentIndex(index);
    output = session->outputView();
}

void MainWindow::createActions() {
    auto addShortcut = [this](const QKeySequence &shortcut, const std::function<void()> &handler) {
        auto *action = new QAction(this);
        action->setShortcut(shortcut);
        connect(action, &QAction::triggered, this, handler);
        addAction(action);
    };
    addShortcut(QKeySequence::Open, [this] { openDialog(); });
    addShortcut(QKeySequence::Save, [this] { saveFile(); });
    addShortcut(QKeySequence::New, [this] { newFile(); });
    addShortcut(QKeySequence("Ctrl+Shift+O"), [this] { openWorkspaceDialog(); });
    addShortcut(QKeySequence("Ctrl+R"), [this] { runFile(); });
    addShortcut(QKeySequence("Ctrl+Shift+T"), [this] {
        Theme::nextAccent(); setStyleSheet(Theme::stylesheet());
        if (auto *button = findChild<QToolButton *>("themeButton"))
            button->setText(QString::fromUtf8("◉  ") + Theme::accentName());
        if (crtOverlay) crtOverlay->update();
        if (auto *topbar = findChild<AmbientTopBar *>("topbar")) topbar->update();
        for (CodeEditor *editor : findChildren<CodeEditor *>()) editor->setLanguageForFile(filePath(editor));
        for (QWidget *widget : findChildren<QWidget *>()) widget->update();
    });
    addShortcut(QKeySequence("Ctrl+Shift+C"), [this] {
        if (crtOverlay) {
            crtOverlay->cycleLevel();
            if (auto *button = findChild<QToolButton *>("crtButton"))
                button->setText("▤  CRT: " + crtOverlay->levelName());
        }
    });
    addShortcut(QKeySequence("Ctrl+Shift+M"), [this] {
        if (!crtOverlay) return;
        const bool reduce = !crtOverlay->reducedMotion();
        crtOverlay->setReducedMotion(reduce);
        if (auto *button = findChild<QToolButton *>("effectsButton"))
            button->setText(reduce ? "FX: REDUCED" : "FX: ON");
    });
}

void MainWindow::addEditor(const QString &path, const QString &text) {
    auto *editor = new CodeEditor;
    editor->setProperty("filePath", path);
    editor->setPlainText(text);
    editor->setProperty("savedText", text);
    editor->setLanguageForFile(path);
    const int index = tabs->addTab(editor, QString());
    tabs->setCurrentIndex(index);
    connect(editor, &QPlainTextEdit::cursorPositionChanged, this, [this] { updateStatus(); });
    connect(editor, &QPlainTextEdit::textChanged, this, [this, editor] { updateEditorTab(editor); });
    updateEditorTab(editor);
    updateStatus();
}

void MainWindow::openStarter() {
    addEditor(QString(), QString());
    output->setPlaceholderText("Run the active file to see output here…");
    appendOutput("CRUX workspace ready. Open a folder or create a file to begin.");
}

void MainWindow::newFile() { addEditor(QString(), QString()); }

void MainWindow::openWorkspaceDialog() {
    const QString folder = QFileDialog::getExistingDirectory(
        this, "Open Workspace Folder", projectRoot,
        QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);
    if (!folder.isEmpty()) setWorkspace(folder);
}

void MainWindow::setWorkspace(const QString &folder) {
    const QFileInfo info(folder);
    if (!info.exists() || !info.isDir()) return;
    projectRoot = QDir::cleanPath(info.absoluteFilePath());
    model->setRootPath(projectRoot);
    tree->setRootIndex(model->index(projectRoot));
    updateWorkspaceDisplay();
}

void MainWindow::updateWorkspaceDisplay() {
    if (!rootLabel) return;
    QString name = QFileInfo(projectRoot).fileName();
    if (name.isEmpty()) name = QDir::toNativeSeparators(projectRoot);
    rootLabel->setText("⌄  " + name.toUpper());
    rootLabel->setToolTip(QDir::toNativeSeparators(projectRoot));
    setWindowTitle("CRUX  /  " + name + " — Development Workspace");
}

void MainWindow::openDialog() {
    const QString path = QFileDialog::getOpenFileName(this, "Open File", projectRoot, "All files (*)");
    if (!path.isEmpty()) openFile(path);
}

void MainWindow::openFile(const QString &path) {
    const QString absolutePath = QFileInfo(path).absoluteFilePath();
    for (int i = 0; i < tabs->count(); ++i) {
        if (filePath(tabs->widget(i)) == absolutePath) {
            tabs->setCurrentIndex(i);
            return;
        }
    }
    QFile file(absolutePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        showCyberWarning(this, "Open failed", "Could not read the selected file.");
        return;
    }
    addEditor(absolutePath, QString::fromUtf8(file.readAll()));
}

bool MainWindow::saveFile(CodeEditor *editor) {
    if (!editor) editor = currentEditor();
    if (!editor) return false;
    QString path = filePath(editor);
    if (path.isEmpty()) {
        path = QFileDialog::getSaveFileName(this, "Save File",
                                            QDir(projectRoot).filePath("untitled.txt"),
                                            "All files (*)");
        if (path.isEmpty()) return false;
    }
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        showCyberWarning(this, "Save failed", "Could not write this file.");
        return false;
    }
    file.write(editor->toPlainText().toUtf8());
    if (!file.commit()) {
        showCyberWarning(this, "Save failed", "Could not finish writing this file.");
        return false;
    }
    editor->setProperty("filePath", QFileInfo(path).absoluteFilePath());
    editor->setProperty("savedText", editor->toPlainText());
    editor->setLanguageForFile(path);
    updateEditorTab(editor);
    updateStatus();
    return true;
}

void MainWindow::updateEditorTab(CodeEditor *editor) {
    const int index = tabs->indexOf(editor);
    if (index < 0) return;
    QString name = QFileInfo(filePath(editor)).fileName();
    if (name.isEmpty()) name = "Untitled";
    const bool dirty = editor->toPlainText() != editor->property("savedText").toString();
    tabs->setTabText(index, (dirty ? "● " : "") + name);
    tabs->setTabToolTip(index, filePath(editor).isEmpty() ? "Unsaved file" : filePath(editor));
    if (tabs->currentWidget() == editor)
        setWindowModified(dirty);
}

bool MainWindow::confirmCloseEditor(int index) {
    auto *editor = static_cast<CodeEditor *>(tabs->widget(index));
    if (!editor || editor->toPlainText() == editor->property("savedText").toString()) return true;
    const QString name = QFileInfo(filePath(editor)).fileName().isEmpty()
                             ? "Untitled" : QFileInfo(filePath(editor)).fileName();
    QMessageBox dialog(this);
    dialog.setWindowTitle("Unsaved changes");
    dialog.setText("Save changes to " + name + " before closing?");
    dialog.setIcon(QMessageBox::Warning);
    dialog.setStandardButtons(QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
    dialog.setDefaultButton(QMessageBox::Save);
    dialog.setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
    dialog.setStyleSheet(QString("QMessageBox{background:%1;color:%2;border:1px solid %3;} QLabel{color:%2;min-width:300px;} QPushButton{background:%4;color:%2;border:1px solid %3;padding:7px 18px;} QPushButton:hover{background:%3;}")
        .arg(Theme::background().name(), Theme::text().name(), Theme::warning().name(), Theme::panel().name()));
    const auto answer = static_cast<QMessageBox::StandardButton>(dialog.exec());
    if (answer == QMessageBox::Save) return saveFile(editor);
    return answer == QMessageBox::Discard;
}

bool MainWindow::confirmCloseAll() {
    for (int i = tabs->count() - 1; i >= 0; --i) {
        if (!confirmCloseEditor(i)) return false;
    }
    return true;
}

void MainWindow::closeEvent(QCloseEvent *event) {
    if (confirmCloseAll()) {
        stopProcess();
        event->accept();
    } else {
        event->ignore();
    }
}

void MainWindow::updateStatus() {
    auto *editor = currentEditor();
    if (!editor) {
        fileStatus->setText("Workspace");
        cursorStatus->clear();
        setWindowModified(false);
        return;
    }
    const QTextCursor cursor = editor->textCursor();
    cursorStatus->setText("Ln " + QString::number(cursor.blockNumber() + 1) +
                          ", Col " + QString::number(cursor.positionInBlock() + 1));
    QString ext = QFileInfo(filePath(editor)).suffix().toUpper();
    if (ext.isEmpty()) ext = "TEXT";
    fileStatus->setText("  " + ext + "  •  UTF-8");
    updateEditorTab(editor);
}

void MainWindow::showTreeContextMenu(const QPoint &position) {
    const QModelIndex index = tree->indexAt(position);
    const QString selectedPath = index.isValid() ? model->filePath(index) : projectRoot;
    const QString directory = index.isValid() && model->isDir(index)
                                  ? selectedPath : QFileInfo(selectedPath).absolutePath();
    QMenu menu(this);
    QAction *openAction = nullptr;
    if (index.isValid() && !model->isDir(index)) openAction = menu.addAction("Open File");
    QAction *newFileAction = menu.addAction("New File…");
    QAction *newFolderAction = menu.addAction("New Folder…");
    QAction *chosen = menu.exec(tree->viewport()->mapToGlobal(position));
    if (chosen == openAction) openFile(selectedPath);
    else if (chosen == newFileAction) createFileIn(directory);
    else if (chosen == newFolderAction) createFolderIn(directory);
}

void MainWindow::createFileIn(const QString &directory) {
    const QString path = QFileDialog::getSaveFileName(this, "Create File",
                                                       QDir(directory).filePath("untitled.txt"),
                                                       "All files (*)");
    if (path.isEmpty()) return;
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        showCyberWarning(this, "Create file failed", "Could not create the selected file.");
        return;
    }
    file.close();
    openFile(path);
}

void MainWindow::createFolderIn(const QString &directory) {
    bool accepted = false;
    const QString name = QInputDialog::getText(this, "New Folder", "Folder name:",
                                               QLineEdit::Normal, QString(), &accepted);
    if (!accepted || name.trimmed().isEmpty()) return;
    if (!QDir(directory).mkdir(name.trimmed())) {
        showCyberWarning(this, "Create folder failed", "Could not create that folder.");
        return;
    }
    tree->expand(model->index(directory));
}

void MainWindow::runFile() {
    auto *editor = currentEditor();
    if (!editor) return;
    if (filePath(editor).isEmpty() || editor->toPlainText() != editor->property("savedText").toString()) {
        if (!saveFile(editor)) return;
    }
    const QString path = filePath(editor);
    const QString ext = QFileInfo(path).suffix().toLower();
    stopProcess();
    if (!output) return;
    runOutput = output;
    output->clear();
    appendOutput("▶  Running " + QFileInfo(path).fileName());

    if (ext == "cpp" || ext == "cc" || ext == "cxx" || ext == "c") {
        const QString suffix = QUuid::createUuid().toString(QUuid::WithoutBraces);
        runBinary = QDir(QDir::tempPath()).filePath("crux-run-" + suffix);
        runWorkingDirectory = QFileInfo(path).absolutePath();
        QStringList args;
        args << (ext == "c" ? "-std=c17" : "-std=c++17") << path
             << "-I" << projectRoot << "-o" << runBinary;
        buildingCpp = true;
        appendOutput("Building with " + QString(ext == "c" ? "gcc" : "g++") + "…");
        launchProcess(ext == "c" ? "gcc" : "g++", args, runWorkingDirectory);
        return;
    }

    QString program;
    QStringList args;
    if (ext == "py" || ext == "pyw") { program = "python3"; args << path; }
    else if (ext == "js" || ext == "mjs" || ext == "cjs") { program = "node"; args << path; }
    else if (ext == "java") { program = "java"; args << path; }
    else if (ext == "go") { program = "go"; args << "run" << path; }
    else if (ext == "sh" || ext == "bash") { program = "bash"; args << path; }
    else {
        appendOutput("No run command is configured for ." + ext + " files. The editor can still open and edit any text file.");
        runOutput.clear();
        return;
    }
    launchProcess(program, args, QFileInfo(path).absolutePath());
}

void MainWindow::launchProcess(const QString &program, const QStringList &arguments,
                               const QString &workingDirectory) {
    auto *startedProcess = new QProcess(this);
    process = startedProcess;
    startedProcess->setWorkingDirectory(workingDirectory);
    connect(startedProcess, &QProcess::readyReadStandardOutput, this, [this, startedProcess] {
        appendOutput(QString::fromLocal8Bit(startedProcess->readAllStandardOutput()));
    });
    connect(startedProcess, &QProcess::readyReadStandardError, this, [this, startedProcess] {
        appendOutput(QString::fromLocal8Bit(startedProcess->readAllStandardError()));
    });
    connect(startedProcess, qOverload<int, QProcess::ExitStatus>(&QProcess::finished),
            this, [this, startedProcess](int code, QProcess::ExitStatus) {
        if (process != startedProcess) return;
        process = nullptr;
        startedProcess->deleteLater();
        if (buildingCpp) {
            buildingCpp = false;
            if (code != 0) {
                appendOutput("Build failed with exit code " + QString::number(code) + ".");
                runOutput.clear();
                return;
            }
            appendOutput("Build complete. Launching…");
            launchProcess(runBinary, {}, runWorkingDirectory);
            return;
        }
        appendOutput("Process finished with exit code " + QString::number(code) + ".");
        runOutput.clear();
    });
    connect(startedProcess, &QProcess::errorOccurred, this,
            [this, startedProcess, program](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart || process != startedProcess) return;
        process = nullptr;
        buildingCpp = false;
        appendOutput("Could not start " + program + ". Check that it is installed and available on PATH.");
        runOutput.clear();
        startedProcess->deleteLater();
    });
    startedProcess->start(program, arguments);
}

void MainWindow::appendOutput(const QString &text) {
    QTextEdit *target = runOutput ? runOutput.data() : output;
    if (!target) return;
    target->moveCursor(QTextCursor::End);
    target->insertPlainText(text);
    if (!text.endsWith('\n')) target->insertPlainText("\n");
    target->ensureCursorVisible();
}

void MainWindow::stopProcess() {
    runOutput.clear();
    if (!process) {
        buildingCpp = false;
        return;
    }
    QProcess *stopped = process;
    process = nullptr;
    buildingCpp = false;
    stopped->disconnect(this);
    stopped->kill();
    stopped->deleteLater();
}

} // namespace crux
