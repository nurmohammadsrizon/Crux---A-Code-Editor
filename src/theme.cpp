#include "crux/theme.h"

namespace crux {
namespace {
Theme::Accent activeAccent = Theme::Accent::Cyan;
}

QColor Theme::background() { return QColor("#070a12"); }
QColor Theme::panel() { return QColor("#0b1220"); }
QColor Theme::text() { return QColor("#d8eaff"); }
QColor Theme::muted() { return QColor("#9aafc3"); }
QColor Theme::dim() { return QColor("#788da6"); }
QColor Theme::primary() {
    switch (activeAccent) {
    case Accent::Magenta: return QColor("#e84ccc");
    case Accent::Acid: return QColor("#a6f542");
    case Accent::Amber: return QColor("#ffc857");
    case Accent::Violet: return QColor("#9b83ff");
    case Accent::Cyan: default: return QColor("#42f5d7");
    }
}
QColor Theme::secondary() { return activeAccent == Accent::Magenta ? QColor("#42f5d7") : QColor("#e84ccc"); }
QColor Theme::warning() { return QColor("#ffc857"); }
QColor Theme::success() { return QColor("#35f2c0"); }
QColor Theme::error() { return QColor("#ff617d"); }
QColor Theme::border() {
    QColor result = primary();
    result.setAlpha(72);
    return result;
}
QColor Theme::syntaxKeyword() { return QColor("#c792ea"); }
QColor Theme::syntaxType() { return QColor("#82aaff"); }
QColor Theme::syntaxString() { return QColor("#c3e88d"); }
QColor Theme::syntaxComment() { return QColor("#6272a4"); }
QColor Theme::syntaxNumber() { return QColor("#f78c6c"); }
QColor Theme::syntaxFunction() { return QColor("#82d9d2"); }
QColor Theme::syntaxKey() { return QColor("#89ddff"); }
QColor Theme::syntaxTag() { return QColor("#f07178"); }
QColor Theme::lineGutter() { return panel(); }
QColor Theme::selection() { return QColor(primary().red(), primary().green(), primary().blue(), 65); }
Theme::Accent Theme::accent() { return activeAccent; }
void Theme::setAccent(Accent value) { activeAccent = value; }
Theme::Accent Theme::nextAccent() {
    activeAccent = static_cast<Accent>((static_cast<int>(activeAccent) + 1) % 5);
    return activeAccent;
}
QString Theme::accentName() {
    switch (activeAccent) {
    case Accent::Magenta: return "MAGENTA";
    case Accent::Acid: return "ACID GREEN";
    case Accent::Amber: return "AMBER";
    case Accent::Violet: return "VIOLET";
    case Accent::Cyan: default: return "CYAN";
    }
}
QString Theme::stylesheet() {
    const QString bg = background().name();
    const QString panelColor = panel().name();
    const QString fg = text().name();
    const QString mutedColor = muted().name();
    const QString dimColor = dim().name();
    const QString accent = primary().name();
    const QString secondaryColor = secondary().name();
    const QString warningColor = warning().name();
    const QString borderColor = QString("rgba(%1,%2,%3,90)")
        .arg(primary().red()).arg(primary().green()).arg(primary().blue());
    return QString(R"(
        QMainWindow, QWidget { background:%1; color:%2; font-family:"JetBrains Mono","Fira Code","Cascadia Mono","DejaVu Sans Mono",monospace; }
        #topbar { background:%3; border-bottom:1px solid %4; }
        #brand { color:%2; font-size:18px; font-weight:900; letter-spacing:4px; }
        #brandMark { color:%5; font-size:23px; font-weight:900; }
        #subtle { color:%6; font-size:9px; letter-spacing:2px; }
        QToolButton { background:%3; color:%7; border:1px solid %4; padding:7px 10px; }
        QToolButton:hover { color:%2; background:#142336; border-color:%5; }
        QToolButton:pressed { color:%1; background:%5; }
        QToolButton:disabled { color:%8; border-color:#26303d; background:#10141c; }
        QToolButton#runButton { color:%1; background:%5; border:1px solid %5; font-weight:900; padding:8px 16px; }
        QToolButton#runButton:hover { background:%2; color:%1; }
        #sidebar { background:%3; border-right:1px solid %4; }
        #panelTitle { color:%5; font-size:10px; font-weight:800; letter-spacing:2px; padding:9px 12px; }
        #sideFoot { color:%5; padding:13px; font-size:10px; border-top:1px solid %4; }
        QTreeView { background:transparent; border:0; color:%7; outline:0; padding:6px; alternate-background-color:#0d1725; }
        QTreeView::item { padding:6px 4px; }
        QTreeView::item:hover { background:#111d2d; color:%2; }
        QTreeView::item:selected { background:#102b37; color:%5; border-left:2px solid %5; }
        QTabWidget::pane { border:0; border-top:1px solid %4; }
        QTabBar::tab { background:%3; color:%8; padding:10px 14px; border-right:1px solid #172b3c; min-width:90px; }
        QTabBar::tab:selected { color:%5; background:%1; border-top:2px solid %5; }
        QTabBar::tab:hover:!selected { color:%6; background:#11182a; }
        QPlainTextEdit { background:%1; color:%2; border:0; selection-background-color:#174558; }
        QLineEdit#terminalInput { background:%1; color:%2; border:1px solid %4; border-left:3px solid %5; padding:7px 9px; selection-background-color:#174558; }
        QLineEdit#terminalInput:focus { border-color:%5; }
        QLabel#terminalPrompt { color:%5; font-size:15px; font-weight:800; }
        #lineArea { background:%3; }
        #terminal { background:%1; border-top:1px solid %6; }
        #terminalOutput { background:transparent; color:%7; border:0; padding:8px 14px; }
        #statusbar { background:%3; color:%7; border-top:1px solid %4; font-size:10px; }
        QSplitter::handle:horizontal { background:%4; width:1px; }
        QSplitter::handle:vertical { background:#163647; height:6px; border-top:1px solid %4; }
        QSplitter::handle:hover { background:%5; }
        QMenu { background:%3; color:%2; border:1px solid %4; }
        QMenu::item { padding:7px 24px; }
        QMenu::item:selected { background:#173247; color:%5; }
        QScrollBar:vertical { background:transparent; width:9px; margin:0; }
        QScrollBar::handle:vertical { background:%4; min-height:24px; }
        QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical { height:0; }
        QScrollBar:horizontal { background:transparent; height:9px; margin:0; }
        QScrollBar::handle:horizontal { background:%4; min-width:24px; }
        QScrollBar::add-line:horizontal,QScrollBar::sub-line:horizontal { width:0; }
    )").arg(bg, fg, panelColor, borderColor, accent, secondaryColor, mutedColor, dimColor, warningColor);
}

} // namespace crux
