#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "definitions.h"

#include <QMainWindow>

#include "controlwidget.h"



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




public slots:
    void OnPlay();
    void OnPause();
    void OnStop();







private:
    Ui::MainWindow *ui;
    ControlWidget* wdgControls;

};
#endif // MAINWINDOW_H
