#include "crux/effects.h"
#include "crux/theme.h"

#include <QApplication>
#include <QMouseEvent>
#include <QPainter>
#include <QPaintEvent>
#include <QStringList>
#include <QVBoxLayout>
#include <QVariantAnimation>

namespace crux {

CyberPanel::CyberPanel(const QString &title, QWidget *parent)
    : QFrame(parent), titleText(title) {
    setFrameShape(QFrame::NoFrame);
    setAttribute(Qt::WA_TranslucentBackground);
}
void CyberPanel::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const QRectF r = rect().adjusted(1, 1, -2, -2);
    QPolygonF shape; shape << r.topLeft() + QPointF(12, 0) << r.topRight()
        << r.bottomRight() - QPointF(12, 0) << r.bottomRight()
        << r.bottomLeft() << r.topLeft() + QPointF(0, 12);
    QLinearGradient fill(r.topLeft(), r.bottomLeft());
    fill.setColorAt(0, QColor(Theme::panel().red(), Theme::panel().green(), Theme::panel().blue(), 245));
    fill.setColorAt(1, QColor(Theme::background().red(), Theme::background().green(), Theme::background().blue(), 248));
    p.setBrush(fill); p.setPen(QPen(Theme::border(), 1)); p.drawPolygon(shape);
    p.setPen(QPen(Theme::warning(), 1));
    p.drawLine(r.topLeft() + QPointF(12, 4), r.topLeft() + QPointF(28, 4));
    p.drawLine(r.topLeft() + QPointF(4, 12), r.topLeft() + QPointF(4, 28));
    p.drawLine(r.bottomRight() - QPointF(12, 4), r.bottomRight() - QPointF(28, 4));
    p.drawLine(r.bottomRight() - QPointF(4, 12), r.bottomRight() - QPointF(4, 28));
    p.setPen(Theme::primary());
    QFont f = font(); f.setFamily("monospace"); f.setBold(true); f.setLetterSpacing(QFont::AbsoluteSpacing, 2); f.setPointSize(9); p.setFont(f);
    p.drawText(QRectF(14, 7, width() - 75, 26), Qt::AlignVCenter, QString::fromUtf8("▍ ") + titleText.toUpper());
    p.setPen(QPen(Theme::border(), 1)); p.drawLine(12, 34, width() - 12, 34);
    for (int i = 0; i < 3; ++i) { p.setPen(Qt::NoPen); p.setBrush(QColor(Theme::primary().red(), Theme::primary().green(), Theme::primary().blue(), 90 + i * 45)); p.drawEllipse(width() - 43 + i * 10, 16, 4, 4); }
}

TypewriterLabel::TypewriterLabel(const QString &text, QWidget *parent) : QLabel(parent) {
    setText(text); setMinimumWidth(fontMetrics().horizontalAdvance(text + "█"));
    timer.setInterval(28);
    connect(&timer, &QTimer::timeout, this, [this] {
        if (index < target.size()) { QLabel::setText(target.left(++index) + (index % 2 ? "▌" : "")); }
        else { QLabel::setText(target); timer.stop(); }
    });
}
void TypewriterLabel::setTypedText(const QString &text, int intervalMs) {
    target = text; index = 0; setMinimumWidth(fontMetrics().horizontalAdvance(text + "█"));
    QLabel::setText(QString()); timer.setInterval(qMax(8, intervalMs)); timer.start();
}

GlitchLabel::GlitchLabel(const QString &text, QWidget *parent) : QLabel(text, parent), labelText(text) {
    timer.setSingleShot(true);
    connect(&timer, &QTimer::timeout, this, [this] { glitched = false; update(); });
}
void GlitchLabel::triggerGlitch() { glitched = true; update(); timer.start(210); }
void GlitchLabel::paintEvent(QPaintEvent *event) {
    if (!glitched) { QLabel::paintEvent(event); return; }
    QPainter p(this); p.setFont(font());
    p.setPen(Theme::secondary()); p.drawText(rect().translated(-2, 0), alignment(), labelText);
    p.setPen(Theme::primary()); p.drawText(rect().translated(2, 0), alignment(), labelText);
    p.setPen(palette().color(QPalette::WindowText)); p.drawText(rect(), alignment(), labelText);
}

SegmentBar::SegmentBar(QWidget *parent) : QWidget(parent) {
    setMinimumHeight(12); animation.setInterval(35);
    connect(&animation, &QTimer::timeout, this, [this] { if (progress >= 100) animation.stop(); else { progress = qMin(100, progress + 4); update(); } });
}
void SegmentBar::setValue(int value) { progress = qBound(0, value, 100); update(); }
void SegmentBar::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event); QPainter p(this); const int count = 24, gap = 3;
    const int cell = qMax(1, (width() - (count - 1) * gap) / count);
    const int filled = progress * count / 100;
    for (int i = 0; i < count; ++i) { QColor c = i < filled ? Theme::primary() : QColor(Theme::dim().red(), Theme::dim().green(), Theme::dim().blue(), 55); if (i == filled && progress < 100) c.setAlpha(120 + (progress % 2) * 100); p.fillRect(i * (cell + gap), 1, cell, height() - 2, c); }
}

CrtOverlay::CrtOverlay(QWidget *parent) : QWidget(parent) {
    setAttribute(Qt::WA_TransparentForMouseEvents); setAttribute(Qt::WA_NoSystemBackground); setAttribute(Qt::WA_TranslucentBackground);
    if (parent) { parent->installEventFilter(this); setGeometry(parent->rect()); }
    timer.setInterval(40); connect(&timer, &QTimer::timeout, this, [this] { ++phase; update(); });
}
CrtOverlay::Level CrtOverlay::level() const { return current; }
CrtOverlay::Level CrtOverlay::cycleLevel() { current = static_cast<Level>((static_cast<int>(current) + 1) % 3); if (current == Level::Full && !reduced) timer.start(); else timer.stop(); update(); return current; }
void CrtOverlay::setReducedMotion(bool value) { reduced = value; if (current == Level::Full && !reduced) timer.start(); else timer.stop(); update(); }
bool CrtOverlay::reducedMotion() const { return reduced; }
QString CrtOverlay::levelName() const { return current == Level::Off ? "OFF" : current == Level::Subtle ? "SUBTLE" : "FULL"; }
bool CrtOverlay::eventFilter(QObject *watched, QEvent *event) { if (watched == parent() && event->type() == QEvent::Resize) setGeometry(parentWidget()->rect()); return QWidget::eventFilter(watched, event); }
void CrtOverlay::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event); if (current == Level::Off) return;
    QPainter p(this); p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(QColor(220, 238, 255, 12), 1)); for (int y = 1; y < height(); y += 4) p.drawLine(0, y, width(), y);
    QRadialGradient vignette(rect().center(), qMax(width(), height()) * 0.72); vignette.setColorAt(0, Qt::transparent); vignette.setColorAt(1, QColor(0, 0, 0, 46)); p.fillRect(rect(), vignette);
    if (current == Level::Full && !reduced) { const int y = phase % qMax(1, height()); QColor sweep = Theme::primary(); sweep.setAlpha(20); p.fillRect(0, y, width(), 2, sweep); }
}

BootSplash::BootSplash(QWidget *parent) : QWidget(parent) {
    setAttribute(Qt::WA_StyledBackground, false); setCursor(Qt::PointingHandCursor);
    timer.setInterval(130); connect(&timer, &QTimer::timeout, this, [this] { ++step; update(); if (step >= 18) skip(); });
}
void BootSplash::start() { if (parentWidget()) setGeometry(parentWidget()->rect()); show(); raise(); timer.start(); }
void BootSplash::skip() {
    timer.stop(); auto *fade = new QVariantAnimation(this); fade->setDuration(450); fade->setStartValue(opacity); fade->setEndValue(0.0); fade->setEasingCurve(QEasingCurve::OutCubic);
    connect(fade, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) { opacity = v.toReal(); update(); });
    connect(fade, &QVariantAnimation::finished, this, &QWidget::deleteLater); fade->start(QAbstractAnimation::DeleteWhenStopped);
}
void BootSplash::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event); QPainter p(this); p.setOpacity(opacity); p.fillRect(rect(), Theme::background());
    QLinearGradient g(0, 0, width(), height()); g.setColorAt(0, QColor(Theme::primary().red(), Theme::primary().green(), Theme::primary().blue(), 22)); g.setColorAt(1, QColor(Theme::secondary().red(), Theme::secondary().green(), Theme::secondary().blue(), 12)); p.fillRect(rect(), g);
    p.setPen(QPen(QColor(Theme::primary().red(), Theme::primary().green(), Theme::primary().blue(), 18), 1)); for (int x=0; x<width(); x+=40) p.drawLine(x,0,x,height()); for (int y=0; y<height(); y+=40) p.drawLine(0,y,width(),y);
    p.setFont(QFont("monospace", 24, QFont::Bold)); p.setPen(Theme::text()); p.drawText(QRect(0, height()/2-110, width(), 42), Qt::AlignCenter, "CRUX // DEVELOPMENT WORKSPACE");
    const QStringList lines = {"> INITIALIZING EDITOR SURFACE ... [ OK ]", "> LOADING FILE EXPLORER ... [ OK ]", "> PREPARING TERMINAL WIDGETS ... [ OK ]", "> APPLYING INTERFACE THEME ... [ OK ]"};
    p.setFont(QFont("monospace", 10)); p.setPen(Theme::primary()); for (int i=0; i<qMin(4, step/3+1); ++i) p.drawText(QRect(width()/2-210,height()/2-45+i*23,420,20), Qt::AlignLeft|Qt::AlignVCenter, lines.at(i));
    const QRect bar(width()/2-180, height()/2+75, 360, 12); p.setPen(QPen(Theme::border(),1)); p.setBrush(Qt::NoBrush); p.drawRect(bar); p.fillRect(bar.adjusted(2,2,-2,-2).left(), bar.top()+2, (bar.width()-4)*qMin(100,step*6)/100, bar.height()-4, Theme::primary());
    p.setPen(Theme::dim()); p.drawText(QRect(0,height()/2+105,width(),24),Qt::AlignCenter,"CLICK TO SKIP  ·  INITIALIZING INTERFACE");
}
void BootSplash::mousePressEvent(QMouseEvent *event) { Q_UNUSED(event); skip(); }

CyberDialog::CyberDialog(const QString &title, QWidget *parent) : QDialog(parent), content(new QWidget(this)) {
    setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint); setModal(true); setMinimumWidth(380);
    setStyleSheet(QString("QDialog{background:%1;color:%2;border:1px solid %3;} QWidget{color:%2;} QPushButton{background:%4;border:1px solid %3;padding:7px 14px;} QPushButton:hover{background:%3;}").arg(Theme::background().name(), Theme::text().name(), Theme::primary().name(), Theme::panel().name()));
    auto *layout = new QVBoxLayout(this); auto *heading = new QLabel(QString::fromUtf8("▍ ") + title.toUpper(), this); heading->setStyleSheet(QString("color:%1;font-weight:bold;letter-spacing:2px;padding:12px;border-bottom:1px solid %2;").arg(Theme::primary().name(), Theme::border().name()));
    layout->addWidget(heading); layout->addWidget(content); layout->setContentsMargins(0,0,0,0);
}
QWidget *CyberDialog::body() const { return content; }
void CyberDialog::paintEvent(QPaintEvent *event) { QDialog::paintEvent(event); QPainter p(this); p.setPen(QPen(Theme::warning(),1)); p.drawLine(0,0,22,0); p.drawLine(0,0,0,22); p.drawLine(width()-22,height()-1,width(),height()-1); p.drawLine(width()-1,height()-22,width()-1,height()); }

} // namespace crux
