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

    msg("Started", this);
    msg("INI: " + ini_path(), this);
    msg("DB: " + db_path(), this);

    wdgControls = new ControlWidget(this);
    ui->layout_baseControls->addWidget(wdgControls);
    wdgControls->setDuration(6234690);
}



MainWindow::~MainWindow()
{
    delete ui;
}































void MainWindow::OnPlay(){

}

void MainWindow::OnPause(){

}

void MainWindow::OnStop(){

}

