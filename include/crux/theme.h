#pragma once

#include <QColor>
#include <QString>

namespace crux {

// The single source of truth for CRUX's interface colors and accent variants.
class Theme final {
public:
    enum class Accent { Cyan, Magenta, Acid, Amber, Violet };
    static QColor background();
    static QColor panel();
    static QColor text();
    static QColor muted();
    static QColor dim();
    static QColor primary();
    static QColor secondary();
    static QColor warning();
    static QColor success();
    static QColor error();
    static QColor border();
    static QColor syntaxKeyword();
    static QColor syntaxType();
    static QColor syntaxString();
    static QColor syntaxComment();
    static QColor syntaxNumber();
    static QColor syntaxFunction();
    static QColor syntaxKey();
    static QColor syntaxTag();
    static QColor lineGutter();
    static QColor selection();
    static QString stylesheet();
    static Accent accent();
    static void setAccent(Accent accent);
    static Accent nextAccent();
    static QString accentName();
};

} // namespace crux
