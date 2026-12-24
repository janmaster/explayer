#ifndef VIDEOWIDGET_H
#define VIDEOWIDGET_H

#include <QColor>
#include <QMetaType>
#include <QPixmap>
#include <QPointer>
#include <QWidget>

#include "definitions.h"

class QCloseEvent;
class QImage;
class QKeyEvent;
class QLayout;
class QMouseEvent;
class QScreen;
class QWindow;

Q_DECLARE_METATYPE(MediaWindow_State)

/*!
 * \brief Виджет отображения видеокадра с тремя режимами окна.
 *
 * Состояния (см. MediaWindow_State в definitions.h):
 *  - STATE_EMBEDDED   — обычный дочерний виджет в layout родителя;
 *  - STATE_FLOATED    — самостоятельное безрамочное окно: перетаскивание
 *                       за внутреннюю область, ресайз за края/углы,
 *                       двойной клик — переход в/из полноэкранного режима;
 *  - STATE_FULLSCREEN — полноэкранное окно на том мониторе, где виджет
 *                       находится в момент перехода.
 *
 * Особенности:
 *  - Мультимониторность: полноэкранный режим выбирает экран по фактическому
 *    положению виджета, геометрии плавающего окна при восстановлении и при
 *    перемещении удерживаются в availableGeometry (с учётом панелей/доков),
 *    удаление монитора приводит к возврату окна на существующий экран.
 *  - Кроссплатформенность (Windows / Linux X11 / Linux Wayland / разные DE):
 *    перемещение и ресайз плавающего окна сначала отдаются системе через
 *    QWindow::startSystemMove()/startSystemResize() (Wayland xdg-shell,
 *    X11 _NET_WM_MOVERESIZE, Windows SC_MOVE/SC_SIZE), и только при отказе
 *    используется ручной fallback.
 *  - HiDPI: кадр масштабируется с учётом devicePixelRatio и кэшируется,
 *    повторное масштабирование выполняется только при изменении размера/DPI.
 *  - Фоновая картинка (заглушка): пока VLC не выводит видео (кадр не задан),
 *    по центру виджета рисуется :/resource/movie_track.png в натуральную
 *    величину (1:1, без масштабирования). Видео выводит сама libVLC в нативное
 *    окно по winId(); на время вывода заглушку отключают setPlaceholderVisible(false).
 *  - Возврат в STATE_EMBEDDED возвращает виджет в исходный layout и на
 *    исходную позицию (если layout ещё существует).
 *
 * Примечание: чтобы виджет мог находиться в STATE_EMBEDDED, он должен быть
 * создан с родителем. Виджет без родителя стартует в STATE_FLOATED.
 */
class VideoWidget : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(MediaWindow_State state READ state WRITE setState NOTIFY stateChanged)

public:
    /*! Режим вписывания кадра в прямоугольник виджета. */
    enum class AspectMode {
        Fit,     ///< Вписать кадр целиком с сохранением пропорций (по умолчанию)
        Crop,    ///< Заполнить виджет с сохранением пропорций и обрезкой краёв
        Stretch  ///< Растянуть кадр на весь виджет (без сохранения пропорций)
    };
    Q_ENUM(AspectMode)

    explicit VideoWidget(QWidget *parent = nullptr);
    ~VideoWidget() override;

    // ---------------- Состояние окна ----------------
    MediaWindow_State state() const noexcept { return m_state; }
    MediaWindow_State previousState() const noexcept { return m_prevState; }
    bool isEmbedded() const noexcept { return m_state == STATE_EMBEDDED; }
    bool isFloated() const noexcept { return m_state == STATE_FLOATED; }

    // ---------------- Кадр ----------------
    void setFrame(const QPixmap &frame);
    void setFrame(const QImage &frame);          ///< Удобно для кадров из libVLC
    QPixmap frame() const { return m_frame; }
    void clearFrame();
    bool loadFrame(const QString &filePath);     ///< true — кадр загружен

    /*!
     * Фоновая картинка (заглушка), отображаемая, пока видео не выводится
     * (кадр не задан / VLC не подключена). По умолчанию в конструкторе
     * загружается ":/resource/movie_track.png", если ресурс присутствует.
     * Рисуется по центру виджета в натуральную величину (1:1), без масштабирования.
     */
    void setPlaceholder(const QPixmap &pixmap);
    void setPlaceholder(const QImage &image);
    bool setPlaceholderFile(const QString &filePath);   ///< true — картинка загружена
    void clearPlaceholder();
    QPixmap placeholder() const { return m_placeholder; }

    /*!
     * Показывать ли заглушку (по умолчанию true). Отключайте на время вывода
     * видео через libVLC, включайте снова, когда видео остановлено/нет соединения.
     */
    void setPlaceholderVisible(bool visible);
    bool isPlaceholderVisible() const noexcept { return m_placeholderVisible; }

    AspectMode aspectMode() const noexcept { return m_aspectMode; }
    void setAspectMode(AspectMode mode);

    void setBackgroundColor(const QColor &color);
    QColor backgroundColor() const noexcept { return m_background; }

    // ---------------- Плавающее окно ----------------
    void setGrabMargin(int pixels);              ///< Зона ресайза у краёв, по умолчанию 8 px
    int grabMargin() const noexcept { return m_grabMargin; }

    void setFloatedBorderColor(const QColor &color);
    QColor floatedBorderColor() const noexcept { return m_borderColor; }

    void setStayOnTop(bool on);                  ///< Поверх других окон (учитывается в FLOATED)
    bool stayOnTop() const noexcept { return m_stayOnTop; }

public slots:
    void setState(MediaWindow_State state);
    void toStateEmbedded();
    void toStateFloated();
    void toStateFullscreen();
    void toggleFullscreen();
    void restorePreviousState();

signals:
    void stateChanged(MediaWindow_State state);
    /*! Геометрия плавающего окна изменилась (частые события объединяются). */
    void geometryChanged(const QRect &geometry);
    /*! Виджет откреплён от родителя и стал самостоятельным окном. */
    void detached();
    /*! Виджет возвращён в родительский layout (STATE_EMBEDDED). */
    void attached();

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void moveEvent(QMoveEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void closeEvent(QCloseEvent *event) override;
    bool event(QEvent *event) override;

private:
    enum class DragKind { None, Move, Resize };

    // Переходы состояний
    void enterEmbedded();
    void enterFloated();
    void enterFullscreen();

    void applyEmbeddedWindowFlags();
    void applyFloatedWindowFlags();
    void applyFullscreenWindowFlags();

    void saveCurrentGeometry();
    void resetInteraction();

    // Взаимодействие с layout родителя
    void detachFromLayout();
    bool reattachToLayout();

    // Геометрия и мониторы
    QRect globalRect() const;
    QScreen *screenForRect(const QRect &rect) const;
    QRect clampToScreen(const QRect &rect) const;
    QPoint clampMovePosition(const QPoint &topLeft) const;
    QRect centeredFloatedRect() const;
    QSize effectiveMinimumSize() const;
    void onScreenRemoved(QScreen *screen);

    // Мышь в плавающем режиме
    Qt::Edges edgesAt(const QPoint &pos) const;
    QCursor cursorForEdges(Qt::Edges edges) const;
    void startPendingDrag(const QPoint &globalPos);
    void updateManualMove(const QPoint &globalPos);
    void updateManualResize(const QPoint &globalPos);
    void updateHoverCursor(const QPoint &pos);

    // Отрисовка и уведомления
    void rebuildFrameCache();
    void scheduleGeometryChanged();

private:
    // Состояние
    MediaWindow_State m_state = STATE_EMBEDDED;
    MediaWindow_State m_prevState = STATE_EMBEDDED;
    bool m_transitioning = false;

    // Родитель и его layout (для возврата в STATE_EMBEDDED)
    QPointer<QWidget> m_embedParent;
    QPointer<QLayout> m_embedLayout;
    int m_embedIndex = -1;

    // Геометрии, сохранённые при выходе из состояния (индексация = MediaWindow_State)
    QRect m_savedGeometry[3];
    bool m_savedGeometryValid[3] = {false, false, false};

    // Перемещение/ресайз плавающего окна
    DragKind m_pendingDrag = DragKind::None;
    Qt::Edges m_pendingEdges;
    Qt::Edges m_resizeEdges;
    bool m_manualMove = false;
    bool m_manualResize = false;
    QPoint m_pressGlobalPos;
    QRect m_pressGeometry;
    bool m_geometrySignalPending = false;
    int m_grabMargin = 8;
    bool m_stayOnTop = true;

    // Кадр
    QPixmap m_frame;
    QPixmap m_placeholder;   ///< Фоновая картинка, рисуется по центру 1:1
    bool m_placeholderVisible = true;
    QPixmap m_scaledFrame;   ///< Кэш кадра, отмасштабированного под текущий размер и DPR
    QRect m_frameRect;       ///< Логический прямоугольник вывода кадра
    bool m_frameDirty = true;
    AspectMode m_aspectMode = AspectMode::Fit;
    QColor m_background = Qt::black;
    QColor m_borderColor = QColor(0x80, 0x80, 0x80);

    // Связь со сменой экрана нативным окном
    QMetaObject::Connection m_screenChangedConnection;
};

#endif // VIDEOWIDGET_H
