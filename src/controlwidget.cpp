#include "controlwidget.h"

#include <limits>

#include <QPainter>
#include <QStyle>
#include <QSignalBlocker>
#include <QEvent>
#include <QStyleOptionSlider>
#include <QToolTip>

namespace {

struct TickSteps {
    qint64 major;
    qint64 medium;
    qint64 minor;
};

TickSteps computeTickSteps(qint64 durationMs)
{
    if (durationMs <= 0)
        return {0, 0, 0};

    const qint64 kMinute = 60 * 1000;
    if (durationMs <= 5 * kMinute)
        return {kMinute, kMinute / 2, 1000};

    static const qint64 kMajorCandidates[] = {
        2 * kMinute,   5 * kMinute,   10 * kMinute,  15 * kMinute,
        30 * kMinute,  60 * kMinute,  120 * kMinute, 240 * kMinute,
        360 * kMinute, 720 * kMinute, 1440 * kMinute
    };
    for (qint64 major : kMajorCandidates) {
        if (durationMs <= major * 5) {
            qint64 medium = major / 2;
            qint64 minor = qMax<qint64>(1000, major / 60);
            return {major, medium, minor};
        }
    }

    const qint64 kHour = 60 * kMinute;
    qint64 hours = (durationMs + kHour - 1) / kHour;
    qint64 major = hours * kHour;
    return {major, major / 2, qMax<qint64>(1000, major / 60)};
}

// Тултип для слайдера: по центру строго над ползунком.
void showSliderToolTip(QSlider* slider, const QStyleOptionSlider& opt, const QString& text)
{
    const QRect groove = slider->style()->subControlRect(QStyle::CC_Slider, &opt, QStyle::SC_SliderGroove, slider);
    const QRect handle = slider->style()->subControlRect(QStyle::CC_Slider, &opt, QStyle::SC_SliderHandle, slider);
    int span = groove.width() - handle.width();
    if (span < 0)
        span = 0;
    const int pos = QStyle::sliderPositionFromValue(opt.minimum, opt.maximum, slider->value(), span, opt.upsideDown);
    const int x = groove.left() + handle.width() / 2 + pos;

    const QFontMetrics fm(QToolTip::font());
    const int tipWidth = fm.horizontalAdvance(text) + 16;
    const int tipHeight = fm.height() + 8;

    const QPoint anchor = slider->mapToGlobal(QPoint(x, 0));
    const QPoint tipPos(anchor.x() - tipWidth / 2, anchor.y() - tipHeight - 4);
    QToolTip::showText(tipPos, text, slider);
}

} // namespace

VolumeSlider::VolumeSlider(QWidget *parent)
    : QSlider{parent}
{
    setMaximum(100);
    setMaximumWidth(120);
    setTracking(true);
    setTickPosition(QSlider::TicksBelow);
    setTickInterval(10);
    setOrientation(Qt::Horizontal);
    setObjectName("VolumeSlider");

    connect(this, &QSlider::sliderPressed, this, [this]() { showVolumeToolTip(); });
    connect(this, &QSlider::sliderMoved, this, [this](int) { showVolumeToolTip(); });
    connect(this, &QSlider::sliderReleased, this, []() { QToolTip::hideText(); });
}

void VolumeSlider::showVolumeToolTip()
{
    QStyleOptionSlider opt;
    initStyleOption(&opt);
    showSliderToolTip(this, opt, ControlWidget::volumeText(value()));
}

DurationSlider::DurationSlider(QWidget *parent)
    : QSlider{parent}
{
    setTracking(true);
    setTickPosition(QSlider::NoTicks);
    setTickInterval(0);
    setOrientation(Qt::Horizontal);
    setObjectName("DurationSlider");
    setMinimumHeight(34);

    connect(this, &QSlider::sliderPressed, this, &DurationSlider::showTimeToolTip);
    connect(this, &QSlider::sliderMoved, this, [this](int) { showTimeToolTip(); });
    connect(this, &QSlider::sliderReleased, this, []() { QToolTip::hideText(); });
}

QSize DurationSlider::sizeHint() const
{
    QSize sz = QSlider::sizeHint();
    sz.setHeight(qMax(sz.height(), 34));
    return sz;
}

void DurationSlider::paintEvent(QPaintEvent *event)
{
    QSlider::paintEvent(event);

    const qint64 duration = maximum() - minimum();
    if (duration <= 0)
        return;

    const TickSteps steps = computeTickSteps(duration);
    if (steps.minor <= 0)
        return;

    QStyleOptionSlider opt;
    initStyleOption(&opt);

    const QRect groove = style()->subControlRect(QStyle::CC_Slider, &opt, QStyle::SC_SliderGroove, this);
    const QRect handle = style()->subControlRect(QStyle::CC_Slider, &opt, QStyle::SC_SliderHandle, this);
    const int span = groove.width() - handle.width();
    if (span <= 0)
        return;

    int bottom = height() - 1;
    int top = groove.bottom() + 4;

    const int maxTickLength = 8;
    if (bottom - top + 1 < maxTickLength) {
        top = bottom - (maxTickLength - 1);
    }
    top = qBound(0, top, bottom);
    if (top > bottom)
        return;

    const int xOffset = groove.left() + handle.width() / 2;
    const int minValue = opt.minimum;
    const int maxValue = opt.maximum;
    if (maxValue <= minValue)
        return;

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, false);

    const QColor baseColor = palette().color(QPalette::WindowText);
    QColor colorMajor = baseColor;
    colorMajor.setAlpha(220);
    QColor colorMedium = baseColor;
    colorMedium.setAlpha(140);
    QColor colorMinor = baseColor;
    colorMinor.setAlpha(80);

    const int maxX = width() - 1;
    for (qint64 t = 0; t <= duration; t += steps.minor) {
        int value = int(qMin<qint64>(t, duration));
        value = qBound(minValue, minValue + value, maxValue);
        const int pos = QStyle::sliderPositionFromValue(minValue, maxValue, value, span, opt.upsideDown);
        int x = xOffset + pos;
        x = qBound(0, x, maxX);

        int length;
        QColor color;
        if (steps.major > 0 && t % steps.major == 0) {
            length = 8;
            color = colorMajor;
        } else if (steps.medium > 0 && t % steps.medium == 0) {
            length = 5;
            color = colorMedium;
        } else {
            length = 3;
            color = colorMinor;
        }

        painter.setPen(QPen(color, 1));
        painter.drawLine(x, top, x, qMin(top + length, bottom));
    }
}

void DurationSlider::showTimeToolTip()
{
    const QString text = ControlWidget::timeText(value());

    QStyleOptionSlider opt;
    initStyleOption(&opt);
    showSliderToolTip(this, opt, text);
}
// **************************************************************************
// **************************************************************************
// **************************************************************************

ControlWidget::ControlWidget(QWidget *parent)
    : QWidget{parent}
{
    setupUi();
    setObjectName("ControlWidget");

    // следим за Enter/Leave на себе и всех суб-виджетах: важно только,
    // внутри ли базового прямоугольника курсор, а не над кем именно он
    installHoverTracker(this);

    connect(vs, &QSlider::valueChanged, this, &ControlWidget::onVolumeChanged);
    connect(btn_mute, &QPushButton::clicked, this, &ControlWidget::onMuteClicked);

    connect(btn_playpause, &QPushButton::clicked, this, &ControlWidget::onPlayPauseClicked);
    connect(btn_backward, &QPushButton::clicked, this, &ControlWidget::onBackwardClicked);
    connect(btn_forward, &QPushButton::clicked, this, &ControlWidget::onForwardClicked);

    // Позиция: программные setDuration()/setPosition() блокируют сигналы ds,
    // поэтому сюда попадают только действия пользователя.
    connect(ds, &QSlider::valueChanged, this, &ControlWidget::onPositionChanged);

    // пока пользователь тащит ползунок позиции, входящий setPosition() игнорируется,
    // иначе плеер дёргал бы ползунок из-под курсора
    connect(ds, &QSlider::sliderPressed, this, [this]() { m_dsDragging = true; });
    connect(ds, &QSlider::sliderReleased, this, [this]() { m_dsDragging = false; });
}

void ControlWidget::setupUi(){
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    lt = new QVBoxLayout(this);
    lt->setContentsMargins(2, 6, 2, 6);
    lt_line1 = new QHBoxLayout();
    lt_line2 = new QHBoxLayout();
    lt_line1->setContentsMargins(0, 0, 0, 0);
    lt_line1->setSpacing(4);
    lt_line2->setContentsMargins(0, 0, 0, 0);
    lt_line2->setSpacing(0);

    lt->addLayout(lt_line1);
    lt->addLayout(lt_line2);

    btn_backward = new QPushButton(this);
    btn_playpause = new QPushButton(this);
    btn_forward = new QPushButton(this);
    btn_mute = new QPushButton(this);

    QSize sz_btn = QSize(20, 20);
    QSize sz_btn_icon = QSize(sz_btn.width() - 2, sz_btn.width() - 2);

    btn_backward->setFixedSize(sz_btn);
    btn_playpause->setFixedSize(sz_btn);
    btn_forward->setFixedSize(sz_btn);
    btn_mute->setFixedSize(sz_btn);

    btn_backward->setIconSize(sz_btn_icon);
    btn_playpause->setIconSize(sz_btn_icon);
    btn_forward->setIconSize(sz_btn_icon);
    btn_mute->setIconSize(sz_btn_icon);

    btn_backward->setIcon(QIcon(":/resource/skip_backward.png"));
    btn_playpause->setIcon(QIcon(":/resource/play.png"));
    btn_forward->setIcon(QIcon(":/resource/skip_forward.png"));
    btn_mute->setIcon(QIcon(":/resource/sound.png"));

    btn_backward->setObjectName("btn_backward");
    btn_playpause->setObjectName("btn_playpause");
    btn_forward->setObjectName("btn_forward");
    btn_mute->setObjectName("btn_mute");

    lbl_title = new QLabel(this);
    lbl_title->setObjectName("lbl_title");

    vs = new VolumeSlider(this);
    QFont t_font;
    t_font.setBold(true);

    lbl_title->setFont(t_font);
    lbl_title->setWordWrap(false);
    lbl_title->setAlignment(Qt::AlignCenter);
    lbl_title->setText("...");

    lt_line1->addWidget(btn_backward);
    lt_line1->addWidget(btn_playpause);
    lt_line1->addWidget(btn_forward);
    lt_line1->addWidget(lbl_title, 1);
    lt_line1->addWidget(btn_mute);
    lt_line1->addWidget(vs);

    // line2 *****************************************************************

    ds = new DurationSlider(this);
    lbl_current_time = new QLabel(this);
    lbl_time = new QLabel(this);

    lbl_current_time->setObjectName("lbl_current_time");
    lbl_time->setObjectName("lbl_time");

    lbl_current_time->setText("00:00");
    lbl_time->setText("00:00");

    lt_line2->addWidget(lbl_current_time);
    lt_line2->addWidget(ds, 1);
    lt_line2->addWidget(lbl_time);

    vs->setValue(lastVolume);
    vs->setToolTip(volumeText(lastVolume));
}


// Координаты курсора не используются вообще: на мультимониторных системах с разным DPI
// QCursor::pos() и mapFromGlobal() живут в разных системах координат. Вместо этого
// считаем, над какими из наших виджетов сейчас курсор (Qt сам шлёт Enter/Leave каждому).
bool ControlWidget::eventFilter(QObject* watched, QEvent* event){
    if(event->type() == QEvent::Enter || event->type() == QEvent::Leave){
        if(auto* w = qobject_cast<QWidget*>(watched)){
            if(event->type() == QEvent::Enter)
                m_hovered.insert(w);
            else
                m_hovered.remove(w);
            updateMouseInside();
        }
    }
    return QWidget::eventFilter(watched, event);
}

void ControlWidget::installHoverTracker(QWidget* w){
    w->installEventFilter(this);
    const QList<QObject*> kids = w->children();
    for(QObject* child : kids){
        if(auto* cw = qobject_cast<QWidget*>(child))
            installHoverTracker(cw);
    }
}

void ControlWidget::updateMouseInside(){
    const bool inside = !m_hovered.isEmpty();
    if(inside == m_mouseInside)
        return;
    if(inside){
        m_mouseInside = true;
        emit user_mouseEntered();
        return;
    }
    // Leave приходит раньше Enter на соседний суб-виджет, поэтому выход решаем
    // после того, как обработаны все Enter/Leave этого перехода
    if(m_leavePending)
        return;
    m_leavePending = true;
    QTimer::singleShot(0, this, [this]() {
        m_leavePending = false;
        if(!m_hovered.isEmpty() || !m_mouseInside)
            return;
        m_mouseInside = false;
        emit user_mouseLeft();
    });
}

QString ControlWidget::volumeText(int value){
    return QString::number(value) + "%";
}

QString ControlWidget::timeText(int64_t ms){
    return ms > 0 ? qint64ToString(ms) : QStringLiteral("00:00");
}

void ControlWidget::updatePlayPauseUi(){
    btn_playpause->setIcon(QIcon(m_playing ? ":/resource/pause.png" : ":/resource/play.png"));
}

void ControlWidget::updateVolumeUi(int value){
    // инварианты UI громкости: иконка mute, тултип, запоминание последней ненулевой громкости
    if(value > 0){
        lastVolume = value;
        btn_mute->setIcon(QIcon(":/resource/sound.png"));
    } else {
        btn_mute->setIcon(QIcon(":/resource/sound_off.png"));
    }
    vs->setToolTip(volumeText(value));
}

void ControlWidget::onVolumeChanged(int value){
    updateVolumeUi(value);
    emit user_volume_changed(value);
}

void ControlWidget::onPositionChanged(int value){
    // пользователь двигает слайдер позиции: время и тултип следуют за ним
    lbl_current_time->setText(timeText(value));
    ds->setToolTip(timeText(value));
    emit user_position_changed(value);
}

void ControlWidget::onPlayPauseClicked(){
    m_playing = !m_playing;
    updatePlayPauseUi();
    emit user_PlayButtonPressed();
}

void ControlWidget::onBackwardClicked(){
    emit user_BackwardButtonPressed();
}

void ControlWidget::onForwardClicked(){
    emit user_ForwardButtonPressed();
}

void ControlWidget::onMuteClicked(){
    toggleMute();
}

void ControlWidget::setDuration(int64_t value){
    const int maxMs = std::numeric_limits<int>::max();
    const int ms = int(qBound<int64_t>(int64_t(0), value, int64_t(maxMs)));

    QSignalBlocker blocker(ds);   // setMaximum() тоже может дёрнуть valueChanged
    lbl_time->setText(timeText(value));
    ds->setMaximum(ms);
    // новое медиа: позиция сбрасывается в начало
    lbl_current_time->setText(timeText(0));
    ds->setValue(0);
    ds->setToolTip(timeText(0));
}

void ControlWidget::setPosition(int64_t value){
    if(m_dsDragging)
        return;                     // пользователь ведёт ползунок: не дёргаем его извне
    value = qBound<int64_t>(int64_t(0), value, int64_t(ds->maximum()));
    QSignalBlocker blocker(ds);
    lbl_current_time->setText(timeText(value));
    ds->setValue(int(value));
    ds->setToolTip(timeText(value));
}

void ControlWidget::setVolume(int value){
    value = qBound(0, value, 100);
    if(value == 0){
        setMute(true);
        return;
    }
    QSignalBlocker blocker(vs);
    vs->setValue(value);
    updateVolumeUi(value);
}

void ControlWidget::setMute(bool isMute){
    if(isMute){
        if(vs->value() == 0)
            return;                     // уже выключено — lastVolume не трогаем
        QSignalBlocker blocker(vs);
        vs->setValue(0);
        updateVolumeUi(0);
    } else {
        if(vs->value() > 0)
            return;                     // звук и так включён
        const int vol = lastVolume > 0 ? lastVolume : kDefaultVolume;
        QSignalBlocker blocker(vs);
        vs->setValue(vol);
        updateVolumeUi(vol);
    }
}

void ControlWidget::toggleMute(){
    setMute(!isMuted());
    emit user_volume_muted(isMuted() ? 1 : 0);
    // слайдер громкости приглушён/восстановлен программно (сигнал valueChanged заблокирован),
    // поэтому сообщаем новую громкость вручную: 0 при mute, lastVolume при unmute
    emit user_volume_changed(currentVolume());
}

void ControlWidget::setTitle(const QString& title){
    lbl_title->setText(title);
}

void ControlWidget::setSeekable(bool seekable){
    ds->setEnabled(seekable);
}

void ControlWidget::setPlaying(bool isPlaying){
    if(m_playing == isPlaying)
        return;
    m_playing = isPlaying;
    updatePlayPauseUi();
}

bool ControlWidget::isPlaying() const{
    return m_playing;
}

int ControlWidget::currentVolume(){
    return vs->value();
}

bool ControlWidget::isMuted() const{
    return vs->value() == 0;
}




