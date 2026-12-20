#include "ui/ImageView.h"

#include <QMouseEvent>
#include <QNativeGestureEvent>
#include <QPainter>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>
#include <iterator>

static constexpr double kMinZoom = 1.0 / 32.0;
static constexpr double kMaxZoom = 32.0;

ImageView::ImageView(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(200, 150);
    setAutoFillBackground(false);
    setAttribute(Qt::WA_OpaquePaintEvent);   // paintEvent covers every pixel
}

void ImageView::setImage(const QImage &image)
{
    const bool sameSize = image.size() == m_image.size();
    m_image = image;
    m_reduced = QImage();
    if (!sameSize) {
        m_center = QPointF(image.width() / 2.0, image.height() / 2.0);
        m_fit = true;
    }
    if (m_fit)
        zoomToFit();
    else
        update();
}

double ImageView::fitZoom() const
{
    if (m_image.isNull())
        return 1.0;
    const double dpr = devicePixelRatioF();
    return std::min({width() * dpr / m_image.width(), height() * dpr / m_image.height(), 1.0});
}

void ImageView::zoomToFit()
{
    m_fit = true;
    m_center = QPointF(m_image.width() / 2.0, m_image.height() / 2.0);
    setZoom(fitZoom(), rect().center());
}

void ImageView::zoomToActualPixels()
{
    m_fit = false;
    setZoom(1.0, rect().center());
}

// Zooming in and out steps through these, as in Photoshop.
static const double kSteps[] = {1.0 / 32, 1.0 / 24, 1.0 / 16, 1.0 / 12, 1.0 / 8, 1.0 / 6,
                                1.0 / 4,  1.0 / 3,  1.0 / 2,  2.0 / 3,  1.0,     2.0,
                                3.0,      4.0,      6.0,      8.0,      12.0,    16.0,
                                24.0,     32.0};

void ImageView::zoomIn()
{
    m_fit = false;
    for (double step : kSteps) {   // the first step above the current zoom
        if (step > m_zoom * 1.001) {
            setZoom(step, rect().center());
            return;
        }
    }
}

void ImageView::zoomOut()
{
    m_fit = false;
    for (int i = int(std::size(kSteps)) - 1; i >= 0; --i) {   // the last step below it
        if (kSteps[i] < m_zoom * 0.999) {
            setZoom(kSteps[i], rect().center());
            return;
        }
    }
}

QPointF ImageView::toImage(QPointF p) const
{
    const double scale = m_zoom / devicePixelRatioF();   // widget points per image pixel
    return m_center + (p - QPointF(rect().center())) / scale;
}

void ImageView::setZoom(double zoom, QPointF anchor)
{
    zoom = std::clamp(zoom, kMinZoom, kMaxZoom);
    const QPointF before = toImage(anchor);
    const bool changed = zoom != m_zoom;
    m_zoom = zoom;
    // Move the centre so that the image point under the anchor stays under it.
    m_center += before - toImage(anchor);
    clampCenter();
    if (changed) {
        m_reduced = QImage();
        emit zoomChanged(m_zoom);
    }
    update();
}

void ImageView::clampCenter()
{
    m_center.setX(std::clamp(m_center.x(), 0.0, double(m_image.width())));
    m_center.setY(std::clamp(m_center.y(), 0.0, double(m_image.height())));
}

void ImageView::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.fillRect(rect(), QColor(64, 64, 64));   // a neutral gray around the image
    if (m_image.isNull())
        return;

    const double dpr = devicePixelRatioF();
    const double scale = m_zoom / dpr;
    const QPointF topLeft = QPointF(rect().center()) - m_center * scale;
    const QRectF target(topLeft, QSizeF(m_image.size()) * scale);

    if (m_zoom < 1.0) {
        // Below 100%, draw a copy reduced once with smoothing: drawing the full image
        // smoothed on every repaint would be far too slow for 45 megapixels.
        const QSize reducedSize(std::max(1, int(std::lround(m_image.width() * m_zoom))),
                                std::max(1, int(std::lround(m_image.height() * m_zoom))));
        if (m_reduced.size() != reducedSize)
            m_reduced = m_image.scaled(reducedSize, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        painter.drawImage(target, m_reduced);
    } else {
        // At 100% and above, draw only the visible part, each image pixel a sharp square.
        const QRectF visible = QRectF(toImage(QPointF(0, 0)), toImage(QPointF(width(), height())))
                                   .intersected(QRectF(m_image.rect()));
        const QRect source = visible.toAlignedRect();
        const QRectF sourceTarget(topLeft + QPointF(source.topLeft()) * scale,
                                  QSizeF(source.size()) * scale);
        painter.drawImage(sourceTarget, m_image, source);
    }
}

void ImageView::resizeEvent(QResizeEvent *)
{
    if (m_fit)
        zoomToFit();
}

// Two-finger scrolling (or the mouse wheel) pans; with Command (Ctrl) it zooms.
void ImageView::wheelEvent(QWheelEvent *event)
{
    if (m_image.isNull())
        return;
    if (event->modifiers() & Qt::ControlModifier) {
        const double steps = event->angleDelta().y() / 120.0;   // 120 is one wheel notch
        m_fit = false;
        setZoom(m_zoom * std::pow(2.0, steps / 2.0), event->position());
    } else {
        QPointF delta = event->pixelDelta();   // trackpads give exact pixels
        if (delta.isNull())
            delta = QPointF(event->angleDelta()) / 120.0 * 40.0;
        m_center -= delta / (m_zoom / devicePixelRatioF());
        clampCenter();
        update();
    }
    event->accept();
}

bool ImageView::event(QEvent *event)
{
    if (event->type() == QEvent::NativeGesture) {
        auto *gesture = static_cast<QNativeGestureEvent *>(event);
        if (gesture->gestureType() == Qt::ZoomNativeGesture && !m_image.isNull()) {
            m_fit = false;
            setZoom(m_zoom * (1.0 + gesture->value()), gesture->position());
            return true;
        }
    }
    return QWidget::event(event);   // [super event:] for everything else
}

void ImageView::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        m_dragging = true;
        m_dragFrom = event->position();
        setCursor(Qt::ClosedHandCursor);
    }
}

void ImageView::mouseMoveEvent(QMouseEvent *event)
{
    if (!m_dragging)
        return;
    m_center -= (event->position() - m_dragFrom) / (m_zoom / devicePixelRatioF());
    m_dragFrom = event->position();
    clampCenter();
    update();
}

void ImageView::mouseReleaseEvent(QMouseEvent *)
{
    m_dragging = false;
    unsetCursor();
}
