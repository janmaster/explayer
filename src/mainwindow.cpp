#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QApplication>
#include <QKeyEvent>

namespace {

bool isMenuToggleKey(const QKeyEvent *ev)
{
    const Qt::KeyboardModifiers mods = ev->modifiers() & ~Qt::KeypadModifier;
    if (mods != Qt::ControlModifier)
        return false;

    if (ev->key() == Qt::Key_M)
        return true;

#if defined(Q_OS_WIN)
    // VK_M = 'M'; скан-код M в scan code set 1 = 0x32
    return ev->nativeVirtualKey() == 'M' || ev->nativeScanCode() == 0x32;
#elif defined(Q_OS_MACOS)
    // kVK_ANSI_M = 0x2E
    return ev->nativeVirtualKey() == 0x2E || ev->nativeScanCode() == 0x2E;
#elif defined(Q_OS_LINUX)
    // X11 keycode 58 (evdev 50 + 8) и evdev scan code 50; keysym 'm'/'M'
    return ev->nativeScanCode() == 58 || ev->nativeScanCode() == 50
           || ev->nativeVirtualKey() == 'm' || ev->nativeVirtualKey() == 'M';
#else
    return ev->nativeVirtualKey() == 'm' || ev->nativeVirtualKey() == 'M';
#endif
}

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    setObjectName("MainWindow");
    setWindowIcon(QIcon(":/resource/movie_track.png"));
    setWindowTitle( APPLICATION_PRODUCT );
    msg << "Started";
    msg << "INI:" << ini_path();
    msg << "DB:" << db_path();

    s = new QSettings(ini_path(), QSettings::IniFormat, this);
    s->setValue("main/start", s->value("main/start", 0).toInt() + 1);
    if(s->value("main/start").toInt() == 1)
        setDefaulSettings();

    ui->menuBar->setVisible(s->value("main/menu_visible", true).toBool());
    qApp->installEventFilter(this);

    wdgControls = new ControlWidget(this);
    wdgControls->setVolume(s->value("audio/volume", 0).toInt());
    ui->layout_baseControls->addWidget(wdgControls);
    connect(wdgControls, &ControlWidget::user_volume_changed, this, &MainWindow::OnUserVolumeChanged);
    connect(wdgControls, &ControlWidget::user_PlayButtonPressed,     this, &MainWindow::OnUserButtonPlayPressed);
    connect(wdgControls, &ControlWidget::user_BackwardButtonPressed, this, &MainWindow::OnUserButtonBackwardPressed);
    connect(wdgControls, &ControlWidget::user_ForwardButtonPressed,  this, &MainWindow::OnUserButtonForwardPressed);
    connect(wdgControls, &ControlWidget::user_mouseLeft,             this, &MainWindow::OnControlsMouseLeft);
    connect(wdgControls, &ControlWidget::user_mouseEntered,          this, &MainWindow::OnControlsMouseEnter);
    msg << "Controls ready";

    wdgMedia = new VideoWidget(this);
    ui->layout_baseVideo->addWidget(wdgMedia);

    //wdgMedia->toStateFloated();

    wdgControls->setDuration(62346);


}

void MainWindow::setDefaulSettings(){
    s->setValue("audio/volume", 30);
    s->setValue("main/menu_visible", true);


    msg << "First start. Default settings created.";
}




MainWindow::~MainWindow()
{
    if (qApp)
        qApp->removeEventFilter(this);
    delete ui;
}


bool MainWindow::isMenuVisible() const
{
    return !ui->menuBar->isHidden();
}

void MainWindow::setMenuVisible(bool visible)
{
    ui->menuBar->setVisible(visible);
    s->setValue("main/menu_visible", visible);
}

void MainWindow::toggleMenuVisible()
{
    setMenuVisible(!isMenuVisible());
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::KeyPress) {
        // Реагируем, когда активна главная или её переданное окно (VideoWidget в FLOATED/FULLSCREEN)
        QWidget *active = QApplication::activeWindow();
        if (active && (active == this || active->parentWidget() == this)) {
            const auto *ke = static_cast<QKeyEvent *>(event);
            if (isMenuToggleKey(ke)) {
                if (!ke->isAutoRepeat())
                    toggleMenuVisible();
                return true;
            }
        }
    }
    return QMainWindow::eventFilter(watched, event);
}


void MainWindow::OnUserVolumeChanged(int value){
    msg << "Volume chaged to " << value;
    s->setValue("audio/volume", value);
    // передача значения плееру
}

void MainWindow::OnUserButtonPlayPressed(){
    msg << "user_PlayButtonPressed";
}

void MainWindow::OnUserButtonBackwardPressed(){
    msg << "user_BackwardButtonPressed";
}

void MainWindow::OnUserButtonForwardPressed(){
    msg << "user_ForwardButtonPressed";
}

void MainWindow::OnControlsMouseLeft(){
    msg << "user_mouseLeft";
}

void MainWindow::OnControlsMouseEnter(){
    msg << "user_mouseEntered";
}
