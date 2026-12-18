#pragma once

#include <QDialog>
#include <QFrame>
#include <QLabel>
#include <QTimer>
#include <QWidget>

class QPaintEvent;
class QMouseEvent;
class QEvent;

namespace crux {

class CyberPanel final : public QFrame {
public:
    explicit CyberPanel(const QString &title, QWidget *parent = nullptr);
protected:
    void paintEvent(QPaintEvent *event) override;
private:
    QString titleText;
};

class TypewriterLabel final : public QLabel {
public:
    explicit TypewriterLabel(const QString &text = QString(), QWidget *parent = nullptr);
    void setTypedText(const QString &text, int intervalMs = 28);
private:
    QString target;
    int index = 0;
    QTimer timer;
};

class GlitchLabel final : public QLabel {
public:
    explicit GlitchLabel(const QString &text = QString(), QWidget *parent = nullptr);
    void triggerGlitch();
protected:
    void paintEvent(QPaintEvent *event) override;
private:
    QString labelText;
    QTimer timer;
    bool glitched = false;
};

class SegmentBar final : public QWidget {
public:
    explicit SegmentBar(QWidget *parent = nullptr);
    void setValue(int value);
protected:
    void paintEvent(QPaintEvent *event) override;
private:
    int progress = 0;
    QTimer animation;
};

class CrtOverlay final : public QWidget {
public:
    enum class Level { Off, Subtle, Full };
    explicit CrtOverlay(QWidget *parent = nullptr);
    Level level() const;
    Level cycleLevel();
    void setReducedMotion(bool reduced);
    bool reducedMotion() const;
    QString levelName() const;
protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
private:
    Level current = Level::Subtle;
    QTimer timer;
    int phase = 0;
    bool reduced = false;
};

class BootSplash final : public QWidget {
public:
    explicit BootSplash(QWidget *parent = nullptr);
    void start();
protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
private:
    QTimer timer;
    int step = 0;
    qreal opacity = 1.0;
    void skip();
};

class CyberDialog final : public QDialog {
public:
    explicit CyberDialog(const QString &title, QWidget *parent = nullptr);
    QWidget *body() const;
protected:
    void paintEvent(QPaintEvent *event) override;
private:
    QWidget *content = nullptr;
};

} // namespace crux
