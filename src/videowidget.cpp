#include "videowidget.h"

#include <QBoxLayout>
#include <QCloseEvent>
#include <QDebug>
#include <QGuiApplication>
#include <QImage>
#include <QKeyEvent>
#include <QLayout>
#include <QMouseEvent>
#include <QPainter>
#include <QScreen>
#include <QStyleHints>
#include <QTimer>
#include <QWindow>

#include <limits>

namespace {

// Сколько пикселей окна должно оставаться видимым в пределах экрана при перетаскивании
constexpr int kVisibleGrip = 48;

// Запасной минимальный размер, если у виджета сброшен minimumSize()
constexpr int kFallbackMinWidth  = 160;
constexpr int kFallbackMinHeight = 90;

// Толщина рамки, рисуемой в плавающем режиме
constexpr int kBorderWidth = 1;

// Размер окна по умолчанию, если у виджета нет осмысленного размера
constexpr int kDefaultFloatedWidth  = 640;
constexpr int kDefaultFloatedHeight = 360;

// Ищет layout (в т.ч. вложенный), непосредственно содержащий widget.
// Возвращает layout и индекс элемента в нём.
QLayout *findLayoutContaining(QLayout *root, QWidget *widget, int *index)
{
    if (!root)
        return nullptr;

    for (int i = 0; i < root->count(); ++i) {
        QLayoutItem *item = root->itemAt(i);
        if (!item)
            continue;

        if (item->widget() == widget) {
            if (index)
                *index = i;
            return root;
        }
        if (QLayout *nested = item->layout()) {
            if (QLayout *found = findLayoutContaining(nested, widget, index))
                return found;
        }
    }
    return nullptr;
}

} // namespace

// ============================================================================
//  Создание / удаление
// ============================================================================

VideoWidget::VideoWidget(QWidget *parent)
    : QWidget(parent)
{
    qRegisterMetaType<MediaWindow_State>("MediaWindow_State");

    setObjectName(QStringLiteral("VideoWidget"));
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMinimumSize(240, 135);

    // Фон и кадр рисуются полностью в paintEvent — системная очистка не нужна
    setAttribute(Qt::WA_OpaquePaintEvent, true);
    setAttribute(Qt::WA_NoSystemBackground, true);

    if (QGuiApplication *app = qGuiApp)
        connect(app, &QGuiApplication::screenRemoved, this, &VideoWidget::onScreenRemoved);

    // Фоновая картинка по умолчанию: показывается, пока не задан кадр
    const QPixmap defaultPlaceholder(QStringLiteral(":/resource/movie_track.png"));
    if (!defaultPlaceholder.isNull())
        m_placeholder = defaultPlaceholder;

    // Без родителя встроенный режим невозможен — стартуем как плавающее окно
    if (!parent) {
        applyFloatedWindowFlags();
        m_state = STATE_FLOATED;
        m_prevState = STATE_FLOATED;
    }
}

VideoWidget::~VideoWidget() = default;

// ============================================================================
//  Отрисовка
// ============================================================================

void VideoWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    if (m_frameDirty)
        rebuildFrameCache();

    QPainter painter(this);
    painter.fillRect(rect(), m_background);

    if (!m_scaledFrame.isNull() && !m_frameRect.isEmpty()) {
        painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
        // m_scaledFrame уже растеризован под размер m_frameRect и DPR виджета.
        // В режиме Crop m_frameRect выходит за rect() — вывод обрежется границей виджета.
        painter.drawPixmap(m_frameRect, m_scaledFrame);
    } else if (m_placeholderVisible && m_frame.isNull() && !m_placeholder.isNull()) {
        // Заглушка (постер) — строго по центру и в натуральную величину, без масштабирования.
        // drawPixmap(QPointF, QPixmap) учитывает devicePixelRatio картинки (HiDPI 1:1).
        const QSizeF logical = m_placeholder.deviceIndependentSize();
        const QPointF pos(qRound((width()  - logical.width())  / 2.0),
                          qRound((height() - logical.height()) / 2.0));
        painter.setRenderHint(QPainter::SmoothPixmapTransform, false);
        painter.drawPixmap(pos, m_placeholder);
    }

    if (m_state == STATE_FLOATED) {
        QPen pen(m_borderColor);
        pen.setWidth(kBorderWidth);
        pen.setCosmetic(true);
        painter.setPen(pen);
        painter.setBrush(Qt::NoBrush);
        painter.drawRect(rect().adjusted(0, 0, -kBorderWidth, -kBorderWidth));
    }
}

void VideoWidget::rebuildFrameCache()
{
    m_frameDirty = false;
    m_frameRect = QRect();
    m_scaledFrame = QPixmap();

    if (m_frame.isNull())
        return;

    const QSize widgetSize = size();
    if (widgetSize.isEmpty())
        return;

    // Размеры кадра берём в физических пикселях — соотношение сторон от DPR не зависит
    const QSizeF srcSize(m_frame.size());
    const QSizeF dstSize(widgetSize);

    QSizeF drawSize;
    switch (m_aspectMode) {
    case AspectMode::Fit:
        drawSize = srcSize.scaled(dstSize, Qt::KeepAspectRatio);
        break;
    case AspectMode::Crop:
        drawSize = srcSize.scaled(dstSize, Qt::KeepAspectRatioByExpanding);
        break;
    case AspectMode::Stretch:
        drawSize = dstSize;
        break;
    }

    if (drawSize.width() < 1.0 || drawSize.height() < 1.0)
        return;

    const qreal dpr = devicePixelRatioF();
    const QSize physical(qMax(1, qRound(drawSize.width() * dpr)),
                         qMax(1, qRound(drawSize.height() * dpr)));

    m_scaledFrame = m_frame.scaled(physical, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    if (m_scaledFrame.isNull())
        m_scaledFrame = m_frame;
    m_scaledFrame.setDevicePixelRatio(dpr);

    // Центрируем; при Crop прямоугольник может выходить за пределы виджета
    const QRectF target((dstSize.width()  - drawSize.width())  / 2.0,
                        (dstSize.height() - drawSize.height()) / 2.0,
                        drawSize.width(), drawSize.height());
    m_frameRect = target.toAlignedRect();
}

void VideoWidget::setFrame(const QPixmap &frame)
{
    m_frame = frame;
    m_frameDirty = true;
    update();
}

void VideoWidget::setFrame(const QImage &frame)
{
    setFrame(frame.isNull() ? QPixmap() : QPixmap::fromImage(frame));
}

void VideoWidget::clearFrame()
{
    m_frame = QPixmap();
    m_frameDirty = true;   // вернуться к фоновой картинке (заглушке)
    update();
}

bool VideoWidget::loadFrame(const QString &filePath)
{
    const QPixmap pixmap(filePath);
    if (pixmap.isNull())
        return false;
    setFrame(pixmap);
    return true;
}

void VideoWidget::setPlaceholder(const QPixmap &pixmap)
{
    m_placeholder = pixmap;
    update();
}

void VideoWidget::setPlaceholder(const QImage &image)
{
    setPlaceholder(image.isNull() ? QPixmap() : QPixmap::fromImage(image));
}

bool VideoWidget::setPlaceholderFile(const QString &filePath)
{
    const QPixmap pixmap(filePath);
    if (pixmap.isNull())
        return false;
    setPlaceholder(pixmap);
    return true;
}

void VideoWidget::clearPlaceholder()
{
    setPlaceholder(QPixmap());
}

void VideoWidget::setPlaceholderVisible(bool visible)
{
    if (m_placeholderVisible == visible)
        return;
    m_placeholderVisible = visible;
    update();
}

void VideoWidget::setAspectMode(AspectMode mode)
{
    if (m_aspectMode == mode)
        return;
    m_aspectMode = mode;
    m_frameDirty = true;
    update();
}

void VideoWidget::setBackgroundColor(const QColor &color)
{
    if (m_background == color)
        return;
    m_background = color;
    update();
}

void VideoWidget::setGrabMargin(int pixels)
{
    m_grabMargin = qBound(0, pixels, 64);
}

void VideoWidget::setFloatedBorderColor(const QColor &color)
{
    if (m_borderColor == color)
        return;
    m_borderColor = color;
    if (m_state == STATE_FLOATED)
        update();
}

void VideoWidget::setStayOnTop(bool on)
{
    if (m_stayOnTop == on)
        return;
    m_stayOnTop = on;

    if (m_state == STATE_FLOATED && !m_transitioning) {
        const QRect saved = geometry();
        m_transitioning = true;
        applyFloatedWindowFlags();
        setGeometry(saved);
        show();
        raise();
        m_transitioning = false;
    }
}

// ============================================================================
//  События
// ============================================================================

void VideoWidget::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    m_frameDirty = true;
    if (m_state == STATE_FLOATED)
        scheduleGeometryChanged();
}

void VideoWidget::moveEvent(QMoveEvent *event)
{
    QWidget::moveEvent(event);
    if (m_state == STATE_FLOATED)
        scheduleGeometryChanged();
}

void VideoWidget::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);

    m_frameDirty = true;

    // Нативное окно может переехать на другой экран (другой DPR) — пересчитываем кадр
    if (QWindow *handle = windowHandle()) {
        if (m_screenChangedConnection)
            disconnect(m_screenChangedConnection);
        m_screenChangedConnection = connect(handle, &QWindow::screenChanged,
                                            this, [this](QScreen *) {
            m_frameDirty = true;
            update();
        });
    }
}

bool VideoWidget::event(QEvent *event)
{
    const bool result = QWidget::event(event);

    if (event->type() == QEvent::WindowStateChange
        && !m_transitioning
        && m_state == STATE_FULLSCREEN
        && !isFullScreen()) {
        // Полноэкранный режим снят извне (менеджер окон, ОС, Win+D и т.п.) —
        // приводим состояние в соответствие. Откладываем, чтобы не менять
        // флаги окна внутри обработки его собственного события.
        QTimer::singleShot(0, this, [this] {
            if (!m_transitioning && m_state == STATE_FULLSCREEN && !isFullScreen())
                restorePreviousState();
        });
    }

    return result;
}

void VideoWidget::closeEvent(QCloseEvent *event)
{
    // Закрытие плавающего/полноэкранного окна возвращает виджет в родителя,
    // чтобы состояние и видимость не расходились.
    if (m_state != STATE_EMBEDDED) {
        event->ignore();
        setState(STATE_EMBEDDED);
        return;
    }
    QWidget::closeEvent(event);
}

void VideoWidget::keyPressEvent(QKeyEvent *event)
{
    switch (event->key()) {
    case Qt::Key_Escape:
        if (m_state == STATE_FULLSCREEN) {
            restorePreviousState();
            event->accept();
            return;
        }
        break;
    case Qt::Key_F11:
        toggleFullscreen();
        event->accept();
        return;
    default:
        break;
    }
    QWidget::keyPressEvent(event);
}

// ============================================================================
//  Мышь: двойной клик и взаимодействие с плавающим окном
// ============================================================================

void VideoWidget::mouseDoubleClickEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        if (m_state == STATE_FULLSCREEN)
            restorePreviousState();
        else
            setState(STATE_FULLSCREEN);
        event->accept();
        return;
    }
    QWidget::mouseDoubleClickEvent(event);
}

void VideoWidget::mousePressEvent(QMouseEvent *event)
{
    if (m_state == STATE_FLOATED && event->button() == Qt::LeftButton) {
        m_pressGlobalPos = event->globalPosition().toPoint();
        m_pressGeometry = geometry();

        const Qt::Edges edges = edgesAt(event->position().toPoint());
        if (edges != Qt::Edges()) {
            m_pendingDrag = DragKind::Resize;
            m_pendingEdges = edges;
        } else {
            m_pendingDrag = DragKind::Move;
            m_pendingEdges = Qt::Edges();
        }
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void VideoWidget::mouseMoveEvent(QMouseEvent *event)
{
    if (m_state != STATE_FLOATED) {
        QWidget::mouseMoveEvent(event);
        return;
    }

    const QPoint globalPos = event->globalPosition().toPoint();

    if (m_manualMove) {
        updateManualMove(globalPos);
        event->accept();
        return;
    }

    if (m_manualResize) {
        updateManualResize(globalPos);
        event->accept();
        return;
    }

    if (m_pendingDrag != DragKind::None) {
        if (!(event->buttons() & Qt::LeftButton)) {
            resetInteraction();
        } else {
            // Не начинаем перемещение/ресайз до превышения порога drag —
            // иначе двойной клик был бы «съеден» системным перемещением окна.
            const int threshold = QGuiApplication::styleHints()->startDragDistance();
            if ((globalPos - m_pressGlobalPos).manhattanLength() >= threshold)
                startPendingDrag(globalPos);
            event->accept();
            return;
        }
    }

    updateHoverCursor(event->position().toPoint());
    event->accept();
}

void VideoWidget::mouseReleaseEvent(QMouseEvent *event)
{
    if (m_state == STATE_FLOATED && event->button() == Qt::LeftButton) {
        if (m_manualMove || m_manualResize) {
            resetInteraction();
            updateHoverCursor(event->position().toPoint());
            scheduleGeometryChanged();
        } else {
            resetInteraction();
        }
        event->accept();
        return;
    }
    QWidget::mouseReleaseEvent(event);
}

// ---------- Вспомогательные методы взаимодействия ----------

Qt::Edges VideoWidget::edgesAt(const QPoint &pos) const
{
    Qt::Edges edges;
    if (m_grabMargin <= 0)
        return edges;

    const int w = width();
    const int h = height();

    if (pos.x() < m_grabMargin)
        edges |= Qt::LeftEdge;
    else if (pos.x() >= w - m_grabMargin)
        edges |= Qt::RightEdge;

    if (pos.y() < m_grabMargin)
        edges |= Qt::TopEdge;
    else if (pos.y() >= h - m_grabMargin)
        edges |= Qt::BottomEdge;

    return edges;
}

QCursor VideoWidget::cursorForEdges(Qt::Edges edges) const
{
    const bool left   = edges.testFlag(Qt::LeftEdge);
    const bool right  = edges.testFlag(Qt::RightEdge);
    const bool top    = edges.testFlag(Qt::TopEdge);
    const bool bottom = edges.testFlag(Qt::BottomEdge);

    if ((left && top) || (right && bottom))
        return Qt::SizeFDiagCursor;
    if ((right && top) || (left && bottom))
        return Qt::SizeBDiagCursor;
    if (left || right)
        return Qt::SizeHorCursor;
    if (top || bottom)
        return Qt::SizeVerCursor;
    return Qt::ArrowCursor;
}

void VideoWidget::updateHoverCursor(const QPoint &pos)
{
    if (m_state != STATE_FLOATED)
        return;
    setCursor(cursorForEdges(edgesAt(pos)));
}

void VideoWidget::startPendingDrag(const QPoint &globalPos)
{
    const DragKind kind = m_pendingDrag;
    const Qt::Edges edges = m_pendingEdges;
    m_pendingDrag = DragKind::None;
    m_pendingEdges = Qt::Edges();

    // Сначала отдаём перемещение/ресайз системе:
    //  - Wayland: xdg_toplevel move/resize (иначе клиент не имеет права двигать окно);
    //  - X11: _NET_WM_MOVERESIZE (корректно работает в GNOME/KDE/Xfce и других WM);
    //  - Windows: SC_MOVE/SC_SIZE.
    if (QWindow *handle = windowHandle()) {
        const bool started = (kind == DragKind::Resize)
                                 ? handle->startSystemResize(edges)
                                 : handle->startSystemMove();
        if (started)
            return;
    }

    // Ручной путь: X11 c WM без поддержки _NET_WM_MOVERESIZE, тайловые WM,
    // Windows при отказе системы. На Wayland сюда попадаем только если
    // композитор не дал startSystem* (ручной move/setGeometry там игнорируется).
    if (kind == DragKind::Resize) {
        m_manualResize = true;
        m_resizeEdges = edges;
        updateManualResize(globalPos);
    } else {
        m_manualMove = true;
        setCursor(Qt::ClosedHandCursor);
        updateManualMove(globalPos);
    }
}

void VideoWidget::updateManualMove(const QPoint &globalPos)
{
    const QPoint delta = globalPos - m_pressGlobalPos;
    move(clampMovePosition(m_pressGeometry.topLeft() + delta));
}

void VideoWidget::updateManualResize(const QPoint &globalPos)
{
    const QPoint delta = globalPos - m_pressGlobalPos;
    QRect g = m_pressGeometry;
    const QSize minSize = effectiveMinimumSize();

    if (m_resizeEdges.testFlag(Qt::LeftEdge)) {
        const int newLeft = qMin(g.left() + delta.x(),
                                 g.right() - minSize.width() + 1);
        g.setLeft(newLeft);
    } else if (m_resizeEdges.testFlag(Qt::RightEdge)) {
        const int newRight = qMax(g.right() + delta.x(),
                                  g.left() + minSize.width() - 1);
        g.setRight(newRight);
    }

    if (m_resizeEdges.testFlag(Qt::TopEdge)) {
        const int newTop = qMin(g.top() + delta.y(),
                                g.bottom() - minSize.height() + 1);
        g.setTop(newTop);
    } else if (m_resizeEdges.testFlag(Qt::BottomEdge)) {
        const int newBottom = qMax(g.bottom() + delta.y(),
                                   g.top() + minSize.height() - 1);
        g.setBottom(newBottom);
    }

    setGeometry(g);
}

// ============================================================================
//  Переходы состояний
// ============================================================================

void VideoWidget::setState(MediaWindow_State state)
{
    switch (state) {
    case STATE_EMBEDDED:
        enterEmbedded();
        break;
    case STATE_FLOATED:
        enterFloated();
        break;
    case STATE_FULLSCREEN:
        enterFullscreen();
        break;
    default:
        qWarning() << "VideoWidget::setState: неизвестное состояние" << static_cast<int>(state);
        break;
    }
}

void VideoWidget::toStateEmbedded()   { enterEmbedded(); }
void VideoWidget::toStateFloated()    { enterFloated(); }
void VideoWidget::toStateFullscreen() { enterFullscreen(); }

void VideoWidget::toggleFullscreen()
{
    if (m_state == STATE_FULLSCREEN)
        restorePreviousState();
    else
        setState(STATE_FULLSCREEN);
}

void VideoWidget::restorePreviousState()
{
    if (m_state == STATE_EMBEDDED)
        return;

    MediaWindow_State target = m_prevState;
    if (target == m_state)
        target = STATE_EMBEDDED;
    setState(target);
}

void VideoWidget::enterFloated()
{
    if (m_state == STATE_FLOATED)
        return;

    m_transitioning = true;

    const MediaWindow_State oldState = m_state;
    saveCurrentGeometry();
    if (oldState == STATE_EMBEDDED)
        detachFromLayout();
    resetInteraction();

    // Цель: сохранённая геометрия (проверенная на существующие экраны)
    // либо центрирование на том экране, где виджет находится сейчас.
    const QRect target = m_savedGeometryValid[STATE_FLOATED]
                             ? clampToScreen(m_savedGeometry[STATE_FLOATED])
                             : centeredFloatedRect();

    applyFloatedWindowFlags();
    setGeometry(target);

    m_prevState = oldState;
    m_state = STATE_FLOATED;
    m_frameDirty = true;

    show();
    raise();
    activateWindow();

    m_transitioning = false;

    emit stateChanged(m_state);
    if (oldState == STATE_EMBEDDED)
        emit detached();
}

void VideoWidget::enterFullscreen()
{
    if (m_state == STATE_FULLSCREEN)
        return;

    m_transitioning = true;

    const MediaWindow_State oldState = m_state;
    saveCurrentGeometry();
    if (oldState == STATE_EMBEDDED)
        detachFromLayout();
    resetInteraction();

    // Экран выбираем по фактическому положению виджета (до смены флагов),
    // чтобы в мультимониторной конфигурации развернуться на «своём» мониторе.
    QScreen *targetScreen = screenForRect(globalRect());
    if (!targetScreen)
        targetScreen = QGuiApplication::primaryScreen();

    applyFullscreenWindowFlags();

    if (targetScreen)
        setGeometry(targetScreen->geometry());

    m_prevState = oldState;
    m_state = STATE_FULLSCREEN;
    m_frameDirty = true;

    showFullScreen();
    raise();
    activateWindow();
    setFocus(Qt::OtherFocusReason);

    m_transitioning = false;

    emit stateChanged(m_state);
    if (oldState == STATE_EMBEDDED)
        emit detached();
}

void VideoWidget::enterEmbedded()
{
    if (m_state == STATE_EMBEDDED)
        return;

    // Встраиваться некуда — остаёмся плавающим окном
    if (!m_embedParent && !parentWidget()) {
        qWarning() << "VideoWidget: нет родителя для STATE_EMBEDDED, остаёмся в STATE_FLOATED";
        enterFloated();
        return;
    }

    m_transitioning = true;

    const MediaWindow_State oldState = m_state;
    saveCurrentGeometry();
    resetInteraction();

    applyEmbeddedWindowFlags();

    QWidget *targetParent = m_embedParent ? m_embedParent.data() : parentWidget();
    if (targetParent && parentWidget() != targetParent)
        setParent(targetParent);

    m_prevState = oldState;
    m_state = STATE_EMBEDDED;
    m_frameDirty = true;
    unsetCursor();

    const bool inLayout = reattachToLayout();
    if (!inLayout && m_savedGeometryValid[STATE_EMBEDDED] && parentWidget())
        setGeometry(m_savedGeometry[STATE_EMBEDDED]);

    show();

    m_transitioning = false;

    emit stateChanged(m_state);
    emit attached();
}

// ---------- Флаги окна ----------

void VideoWidget::applyEmbeddedWindowFlags()
{
    setWindowState(Qt::WindowNoState);
    setWindowFlags(Qt::Widget);
}

void VideoWidget::applyFloatedWindowFlags()
{
    Qt::WindowFlags flags = Qt::Window | Qt::FramelessWindowHint;
    if (m_stayOnTop)
        flags |= Qt::WindowStaysOnTopHint;
    setWindowState(Qt::WindowNoState);
    setWindowFlags(flags);
}

void VideoWidget::applyFullscreenWindowFlags()
{
    setWindowState(Qt::WindowNoState);
    setWindowFlags(Qt::Window | Qt::FramelessWindowHint);
}

// ---------- Сохранение состояния ----------

void VideoWidget::saveCurrentGeometry()
{
    // Полноэкранная геометрия всегда определяется экраном — её не сохраняем
    if (m_state == STATE_FULLSCREEN)
        return;

    m_savedGeometry[m_state] = geometry();
    m_savedGeometryValid[m_state] = true;
}

void VideoWidget::resetInteraction()
{
    m_pendingDrag = DragKind::None;
    m_pendingEdges = Qt::Edges();
    m_resizeEdges = Qt::Edges();
    m_manualMove = false;
    m_manualResize = false;
}

// ---------- Layout родителя ----------

void VideoWidget::detachFromLayout()
{
    QWidget *host = parentWidget();
    m_embedParent = host;
    m_embedLayout = nullptr;
    m_embedIndex = -1;

    QLayout *layout = host ? findLayoutContaining(host->layout(), this, &m_embedIndex) : nullptr;
    if (layout) {
        m_embedLayout = layout;
        // removeWidget не меняет родителя — виджет остаётся «принадлежащим»
        // host'у (важно для времени жизни), но перестаёт управляться layout'ом.
        layout->removeWidget(this);
    }
}

bool VideoWidget::reattachToLayout()
{
    QLayout *layout = m_embedLayout;   // QPointer: nullptr, если layout уже удалён
    if (!layout)
        return false;

    // Родитель layout'а мог измениться — возвращаем виджет туда, где он был
    if (QWidget *host = layout->parentWidget(); host && parentWidget() != host)
        setParent(host);

    if (auto *box = qobject_cast<QBoxLayout *>(layout)) {
        if (box->indexOf(this) == -1) {
            const int idx = qBound(0, m_embedIndex, box->count());
            box->insertWidget(idx, this);
        }
    } else if (layout->indexOf(this) == -1) {
        layout->addWidget(this);
    }

    layout->activate();
    return true;
}

// ============================================================================
//  Геометрия и мониторы
// ============================================================================

QRect VideoWidget::globalRect() const
{
    // У top-level окна geometry() уже в глобальных координатах,
    // у дочернего виджета — в координатах родителя.
    if (isWindow())
        return geometry();
    return QRect(mapToGlobal(QPoint(0, 0)), size());
}

QScreen *VideoWidget::screenForRect(const QRect &rect) const
{
    if (QScreen *screen = QGuiApplication::screenAt(rect.center()))
        return screen;

    const auto screens = QGuiApplication::screens();
    if (screens.isEmpty())
        return nullptr;

    // Центр вне всех экранов — берём экран с максимальным пересечением
    QScreen *best = nullptr;
    qint64 bestArea = 0;
    for (QScreen *screen : screens) {
        const QRect inter = screen->geometry().intersected(rect);
        if (inter.isEmpty())
            continue;
        const qint64 area = qint64(inter.width()) * inter.height();
        if (area > bestArea) {
            bestArea = area;
            best = screen;
        }
    }
    if (best)
        return best;

    // Пересечения нет вовсе — ближайший по расстоянию экран
    best = nullptr;
    int bestDist = std::numeric_limits<int>::max();
    const QPoint c = rect.center();
    for (QScreen *screen : screens) {
        const QRect g = screen->geometry();
        const int dx = c.x() < g.left() ? g.left() - c.x()
                                        : (c.x() > g.right() ? c.x() - g.right() : 0);
        const int dy = c.y() < g.top() ? g.top() - c.y()
                                       : (c.y() > g.bottom() ? c.y() - g.bottom() : 0);
        const int dist = dx * dx + dy * dy;
        if (dist < bestDist) {
            bestDist = dist;
            best = screen;
        }
    }
    return best ? best : QGuiApplication::primaryScreen();
}

QRect VideoWidget::clampToScreen(const QRect &rect) const
{
    QScreen *screen = screenForRect(rect);
    if (!screen)
        return rect;

    // availableGeometry, а не geometry: учитывает панели/доки/таскбары любых DE
    const QRect avail = screen->availableGeometry();
    const QSize minSize = effectiveMinimumSize();

    QSize sz = rect.size();
    if (sz.isEmpty())
        sz = minSize;
    sz.setWidth(qBound(qMin(minSize.width(), avail.width()),
                       sz.width(), avail.width()));
    sz.setHeight(qBound(qMin(minSize.height(), avail.height()),
                        sz.height(), avail.height()));

    const int x = qBound(avail.left(), rect.x(),
                         qMax(avail.left(), avail.right() - sz.width() + 1));
    const int y = qBound(avail.top(), rect.y(),
                         qMax(avail.top(), avail.bottom() - sz.height() + 1));

    return QRect(QPoint(x, y), sz);
}

QPoint VideoWidget::clampMovePosition(const QPoint &topLeft) const
{
    const QSize currentSize = size();
    const QRect proposed(topLeft, currentSize);
    QScreen *screen = screenForRect(proposed);
    if (!screen)
        return topLeft;

    const QRect avail = screen->availableGeometry();
    const int gripX = qMin(kVisibleGrip, currentSize.width());
    const int gripY = qMin(kVisibleGrip, currentSize.height());

    // Окно можно сдвинуть за край, но не полностью: слева/справа/снизу
    // остаётся kVisibleGrip пикселей, сверху — не выходим за верхнюю границу.
    const int minX = avail.left() - currentSize.width() + gripX;
    const int maxX = avail.right() - gripX + 1;
    const int minY = avail.top();
    const int maxY = avail.bottom() - gripY + 1;

    const int x = qBound(minX, topLeft.x(), qMax(minX, maxX));
    const int y = qBound(minY, topLeft.y(), qMax(minY, maxY));
    return QPoint(x, y);
}

QRect VideoWidget::centeredFloatedRect() const
{
    QScreen *screen = screenForRect(globalRect());
    if (!screen)
        screen = QGuiApplication::primaryScreen();
    if (!screen)
        return QRect(QPoint(0, 0), size());

    const QRect avail = screen->availableGeometry();
    const QSize minSize = effectiveMinimumSize();

    // Предпочитаем встроенный размер, затем текущий, иначе 640x360
    QSize sz;
    if (m_savedGeometryValid[STATE_EMBEDDED])
        sz = m_savedGeometry[STATE_EMBEDDED].size();
    else if (!isFullScreen())
        sz = size();
    if (sz.isEmpty() || sz.width() <= 0 || sz.height() <= 0)
        sz = QSize(kDefaultFloatedWidth, kDefaultFloatedHeight);

    // Не больше 80% доступной области экрана
    sz.setWidth(qMin(sz.width(), qMax(1, avail.width() * 8 / 10)));
    sz.setHeight(qMin(sz.height(), qMax(1, avail.height() * 8 / 10)));
    sz = sz.expandedTo(minSize);
    sz.setWidth(qMin(sz.width(), avail.width()));
    sz.setHeight(qMin(sz.height(), avail.height()));

    const int x = avail.left() + (avail.width() - sz.width()) / 2;
    const int y = avail.top() + (avail.height() - sz.height()) / 2;
    return QRect(QPoint(x, y), sz);
}

QSize VideoWidget::effectiveMinimumSize() const
{
    QSize s = minimumSize();
    if (s.width() <= 0)
        s.setWidth(kFallbackMinWidth);
    if (s.height() <= 0)
        s.setHeight(kFallbackMinHeight);
    return s;
}

void VideoWidget::onScreenRemoved(QScreen *)
{
    if (m_state == STATE_EMBEDDED)
        return;

    // Список экранов и их геометрия обновляются после сигнала — переносим на
    // следующий цикл событий.
    QTimer::singleShot(0, this, [this] {
        if (m_state == STATE_FLOATED) {
            const QRect clamped = clampToScreen(geometry());
            if (clamped != geometry())
                setGeometry(clamped);
        } else if (m_state == STATE_FULLSCREEN) {
            // Монитор с полноэкранным окном исчез — разворачиваемся на оставшемся
            if (QScreen *screen = screenForRect(globalRect())) {
                m_transitioning = true;
                setWindowState(Qt::WindowNoState);
                setGeometry(screen->geometry());
                showFullScreen();
                m_transitioning = false;
            }
        }
    });
}

// ============================================================================
//  Уведомления
// ============================================================================

void VideoWidget::scheduleGeometryChanged()
{
    if (m_state != STATE_FLOATED || m_geometrySignalPending)
        return;

    m_geometrySignalPending = true;
    QMetaObject::invokeMethod(this, [this] {
        m_geometrySignalPending = false;
        if (m_state == STATE_FLOATED)
            emit geometryChanged(geometry());
    }, Qt::QueuedConnection);
}
