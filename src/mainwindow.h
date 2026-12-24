#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "definitions.h"

#include <QMainWindow>
#include <QSettings>
#include "controlwidget.h"
#include "videowidget.h"


QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;


    void setDefaulSettings();

    bool isMenuVisible() const;

public slots:
    void setMenuVisible(bool visible);
    void toggleMenuVisible();

    void OnUserButtonPlayPressed();
    void OnUserButtonBackwardPressed();
    void OnUserButtonForwardPressed();
    void OnUserVolumeChanged(int);

    void OnControlsMouseLeft();
    void OnControlsMouseEnter();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    Ui::MainWindow *ui;
    QSettings* s;
    ControlWidget       *wdgControls;
    VideoWidget         *wdgMedia;

};
#endif // MAINWINDOW_H
