#include "mainwindow.h"
#include "ui_mainwindow.h"


MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    setObjectName("MainWindow");
    setWindowIcon(QIcon(":/resource/movie_track.png"));
    setWindowTitle( APPLICATION_PRODUCT );


}



MainWindow::~MainWindow()
{
    delete ui;
}



