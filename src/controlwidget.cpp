#include "controlwidget.h"

#include <QPainter>
#include <QStyle>
#include <QStyleOptionSlider>
#include <QToolTip>

namespace {

struct TickSteps {
    qint64 major;
    qint64 medium;
    qint64 minor;
};

// РџРѕРґР±РѕСЂ С€Р°РіРѕРІ С€С‚СЂРёС…РѕРІ РїРѕ РґР»РёС‚РµР»СЊРЅРѕСЃС‚Рё:
// РґРѕ 5 РјРёРЅСѓС‚ вЂ” С„РёРєСЃРёСЂРѕРІР°РЅРЅР°СЏ С€РєР°Р»Р° (1 РјРёРЅ / 30 СЃ / 1 СЃ),
// СЃРІС‹С€Рµ вЂ” РјР°СЃС€С‚Р°Р±РёСЂРѕРІР°РЅРёРµ: РєСЂСѓРїРЅС‹Р№ С€Р°Рі РёР· СЂСЏРґР°, С‡С‚РѕР±С‹ РЅР° С€РєР°Р»Рµ Р±С‹Р»Рѕ РЅРµ Р±РѕР»СЊС€Рµ ~5 РєСЂСѓРїРЅС‹С… РґРµР»РµРЅРёР№.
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

    // РћС‡РµРЅСЊ Р±РѕР»СЊС€Р°СЏ РґР»РёС‚РµР»СЊРЅРѕСЃС‚СЊ вЂ” С€Р°Рі РєСЂР°С‚РµРЅ С‡Р°СЃР°Рј.
    const qint64 kHour = 60 * kMinute;
    qint64 hours = (durationMs + kHour - 1) / kHour;
    qint64 major = hours * kHour;
    return {major, major / 2, qMax<qint64>(1000, major / 60)};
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
    // РЈ РЅРµРєРѕС‚РѕСЂС‹С… СЃС‚РёР»РµР№ (РЅР°РїСЂРёРјРµСЂ, windows11) groove Р·Р°РЅРёРјР°РµС‚ РІСЃСЋ РІС‹СЃРѕС‚Сѓ РІРёРґР¶РµС‚Р°,
    // РїРѕСЌС‚РѕРјСѓ РїРѕРґ С€С‚СЂРёС…Рё РѕС‚РІРѕРґРёРј РїРѕР»РѕСЃСѓ РІРЅРёР·Сѓ РІРёРґР¶РµС‚Р°.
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
    const QString text = value() > 0 ? qint64ToString(value()) : QStringLiteral("00:00");

    // РџРѕР·РёС†РёСЏ РїРѕР»Р·СѓРЅРєР° РІ РєРѕРѕСЂРґРёРЅР°С‚Р°С… РІРёРґР¶РµС‚Р°
    QStyleOptionSlider opt;
    initStyleOption(&opt);
    const QRect groove = style()->subControlRect(QStyle::CC_Slider, &opt, QStyle::SC_SliderGroove, this);
    const QRect handle = style()->subControlRect(QStyle::CC_Slider, &opt, QStyle::SC_SliderHandle, this);
    int span = groove.width() - handle.width();
    if (span < 0)
        span = 0;
    const int pos = QStyle::sliderPositionFromValue(opt.minimum, opt.maximum, value(), span, opt.upsideDown);
    const int x = groove.left() + handle.width() / 2 + pos;

    // Р Р°Р·РјРµСЂ С‚СѓР»С‚РёРїР°, С‡С‚РѕР±С‹ РѕС‚С†РµРЅС‚СЂРёСЂРѕРІР°С‚СЊ РµРіРѕ СЃС‚СЂРѕРіРѕ РЅР°Рґ РїРѕР»Р·СѓРЅРєРѕРј
    const QFontMetrics fm(QToolTip::font());
    const int tipWidth = fm.horizontalAdvance(text) + 16;
    const int tipHeight = fm.height() + 8;

    const QPoint anchor = mapToGlobal(QPoint(x, 0));
    const QPoint tipPos(anchor.x() - tipWidth / 2, anchor.y() - tipHeight - 4);
    QToolTip::showText(tipPos, text, this);
}
// **************************************************************************
// **************************************************************************
// **************************************************************************

ControlWidget::ControlWidget(QWidget *parent)
    : QWidget{parent}
{
    setupUi();
    setMouseTracking(true);
    setObjectName("ControlWidget");
}

void ControlWidget::setupUi(){
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    lt = new QVBoxLayout(this);
    lt->setContentsMargins(2, 6, 2, 6);
    lt_line1 = new QHBoxLayout();
    lt_line2 = new QHBoxLayout();
    lt_line1->setContentsMargins(0, 0, 0, 0);
    lt_line1->setSpacing(0);

    lt->addLayout(lt_line1);
    lt->addLayout(lt_line2);

    btn_backward = new QPushButton(this);
    btn_playpause = new QPushButton(this);
    btn_forward = new QPushButton(this);
    btn_mute = new QPushButton(this);

    QSize sz_btn = QSize(28, 28);
    QSize sz_btn_icon = QSize(sz_btn.width() - 8, sz_btn.width() - 8);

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

    lbl_title = new QLabel(this);
    lbl_current_time = new QLabel(this);
    lbl_time = new QLabel(this);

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

    lbl_current_time->setText("00:00");
    lbl_time->setText("00:00");

    lt_line2->addWidget(lbl_current_time);
    lt_line2->addWidget(ds, 1);
    lt_line2->addWidget(lbl_time);

}


void ControlWidget::setDuration(int64_t value){
    lbl_time->setText(qint64ToString(value));
    ds->setMaximum(value);

}

void ControlWidget::setPosition(int64_t value){
    lbl_current_time->setText(qint64ToString(value));
    ds->setValue(value);
    ds->setToolTip(qint64ToString(value));
}

void ControlWidget::setVolume(int value){
    if(value <= 100){
        vs->setValue(value);
        vs->setToolTip(qint64ToString(value));
    }
}

void ControlWidget::setMute(){

}




