#ifndef CONTROLWIDGET_H
#define CONTROLWIDGET_H

#include <QObject>
#include <QWidget>
#include <QLayout>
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
public slots:
    void setDuration(int64_t);
    void setPosition(int64_t);
    void setVolume(int);
    void setMute();

private:
    void setupUi();

signals:
    void duration_changed(int64_t);
    void position_changed(int64_t);
    void volume_changed(int);
    void volume_muted(int);
};

#endif // CONTROLWIDGET_H
