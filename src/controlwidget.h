#ifndef CONTROLWIDGET_H
#define CONTROLWIDGET_H

#include <cstdint>

#include <QObject>
#include <QSet>
#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QSlider>
#include <QTimer>
#include <QLabel>
#include <QKeyEvent>
#include <QCursor>
#include <QScreen>
#include <QSettings>
#include <QApplication>

#include "definitions.h"

class VolumeSlider : public QSlider
{
    Q_OBJECT
public:
    explicit VolumeSlider(QWidget *parent = nullptr);

private:
    void showVolumeToolTip();
};


class DurationSlider : public QSlider
{
    Q_OBJECT
public:
    explicit DurationSlider(QWidget *parent = nullptr);
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    void showTimeToolTip();
};



// **************************************************************************
// **************************************************************************
// **************************************************************************


class ControlWidget : public QWidget
{
    Q_OBJECT
public:
    explicit ControlWidget(QWidget *parent = nullptr);

    int currentVolume();
    bool isMuted() const;
    bool isPlaying() const;

private:
    QVBoxLayout* lt;

    QHBoxLayout* lt_line1;
    QHBoxLayout* lt_line2;

private:
    QPushButton* btn_backward;
    QPushButton* btn_playpause;
    QPushButton* btn_forward;
    QPushButton* btn_mute;

private:
    QLabel* lbl_title;
    QLabel* lbl_current_time;
    QLabel* lbl_time;

private:
    VolumeSlider*   vs;
    DurationSlider* ds;

    static constexpr int kDefaultVolume = 80;
    int lastVolume = kDefaultVolume;   // последняя ненулевая громкость (для unmute)
    bool m_playing = false;            // состояние кнопки Play/Pause
    bool m_dsDragging = false;         // пользователь в текущий момент тащит ползунок позиции

public slots:
    void setDuration(int64_t);
    void setPosition(int64_t);
    void setVolume(int);
    void setMute(bool isMute = true);
    void toggleMute();
    void setPlaying(bool isPlaying);
    void setTitle(const QString& title);
    void setSeekable(bool seekable);

private slots:
    // элементы управления -> внутренние слоты
    void onPlayPauseClicked();
    void onBackwardClicked();
    void onForwardClicked();
    void onMuteClicked();
    void onVolumeChanged(int value);
    void onPositionChanged(int value);

public:
    static QString volumeText(int value);
    static QString timeText(int64_t ms);

private:
    void setupUi();
    void installHoverTracker(QWidget* w);   // вешает фильтр Enter/Leave на w и всех детей
    void updateMouseInside();               // пересчёт «мышь в прямоугольнике виджета» + эмиссия
    void updateVolumeUi(int value);   // иконка mute + тултип + lastVolume, без эмиссии
    void updatePlayPauseUi();         // иконка play/pause по m_playing, без эмиссии

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    bool m_mouseInside = false;       // мышь в пределах базового прямоугольника виджета
    bool m_leavePending = false;      // отложенное решение о выходе (ждём Enter соседнего суб-виджета)
    QSet<QWidget*> m_hovered;         // я и потомки, над которыми сейчас курсор (по Enter/Leave)

signals:
    void user_position_changed(int64_t);
    // пользователь подвинул слайдер громкости: новое значение 0..100 (0 — звук выключен)
    void user_volume_changed(int);
    // пользователь нажал кнопку mute: 1 — выключил звук, 0 — включил
    void user_volume_muted(int);

    // мышь вошла в базовый прямоугольник виджета (неважно, над каким суб-виджетом)
    void user_mouseEntered();
    // мышь вышла за пределы базового прямоугольника виджета
    void user_mouseLeft();

    void user_PlayButtonPressed();
    void user_BackwardButtonPressed();
    void user_ForwardButtonPressed();


};

#endif // CONTROLWIDGET_H
