#include "ui/ImageView.h"

#include <QMouseEvent>
#include <QNativeGestureEvent>
#include <QLineF>
#include <QPainter>
#include <QPolygonF>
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
        m_gridShown = false;   // a grid placed on another photo means nothing here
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

QPointF ImageView::toWidget(QPointF p) const
{
    const double scale = m_zoom / devicePixelRatioF();
    return QPointF(rect().center()) + (p - m_center) * scale;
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
    if (m_gridShown)
        paintCardGrid(painter);
}

// ---- The ColorChecker grid ------------------------------------------------------

static const char *const kCornerNames[4] = {"Dark skin", "Bluish green", "Black", "White"};

void ImageView::showCardGrid(bool show)
{
    if (show && !m_gridShown && !m_image.isNull()) {
        // Start as a card-shaped grid in the middle of the photo, a third of its width.
        const double w = m_image.width() / 3.0, h = w * 3.0 / 5.0;   // centres: 5 by 3 gaps
        const double x = m_center.x() - w / 2, y = m_center.y() - h / 2;
        m_corners.p[0] = {x, y};
        m_corners.p[1] = {x + w, y};
        m_corners.p[2] = {x + w, y + h};
        m_corners.p[3] = {x, y + h};
    }
    m_gridShown = show && !m_image.isNull();
    update();
}

int ImageView::handleAt(QPointF widgetPoint) const
{
    for (int i = 0; i < 4; ++i) {
        const QPointF h = toWidget(QPointF(m_corners.p[i].x, m_corners.p[i].y));
        if (QLineF(h, widgetPoint).length() <= 12.0)
            return i;
    }
    return -1;
}

void ImageView::paintCardGrid(QPainter &painter)
{
    painter.setRenderHint(QPainter::Antialiasing);
    auto widgetPoint = [this](double column, double row) {
        const ColorChecker::Point p = ColorChecker::gridToImage(m_corners, column, row);
        return toWidget(QPointF(p.x, p.y));
    };
    // The card's outline, half a patch beyond the corner centres.
    const QPolygonF outline({widgetPoint(-0.5, -0.5), widgetPoint(5.5, -0.5),
                             widgetPoint(5.5, 3.5), widgetPoint(-0.5, 3.5)});
    // Each line twice, dark under light, so it shows on any colour.
    for (int pass = 0; pass < 2; ++pass) {
        painter.setPen(QPen(pass == 0 ? QColor(0, 0, 0, 160) : QColor(255, 255, 255),
                            pass == 0 ? 3.0 : 1.0));
        painter.setBrush(Qt::NoBrush);
        painter.drawPolygon(outline);
        // The 24 sample areas.
        for (int row = 0; row < ColorChecker::kRows; ++row)
            for (int column = 0; column < ColorChecker::kColumns; ++column)
                painter.drawPolygon(QPolygonF({widgetPoint(column - 0.2, row - 0.2),
                                               widgetPoint(column + 0.2, row - 0.2),
                                               widgetPoint(column + 0.2, row + 0.2),
                                               widgetPoint(column - 0.2, row + 0.2)}));
    }
    // The four handles, named.
    for (int i = 0; i < 4; ++i) {
        const QPointF h = toWidget(QPointF(m_corners.p[i].x, m_corners.p[i].y));
        painter.setPen(QPen(Qt::black, 1.5));
        painter.setBrush(i == m_draggedHandle ? QColor(255, 200, 0) : QColor(255, 255, 255));
        painter.drawEllipse(h, 7.0, 7.0);
        const QString name = kCornerNames[i];
        const QPointF textAt = h + QPointF(i == 1 || i == 2 ? 12 : -12 - painter.fontMetrics().horizontalAdvance(name),
                                           i < 2 ? -12 : 22);
        painter.setPen(QColor(0, 0, 0, 200));
        painter.drawText(textAt + QPointF(1, 1), name);
        painter.setPen(Qt::white);
        painter.drawText(textAt, name);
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
    if (m_gridShown && event->button() == Qt::LeftButton) {
        m_draggedHandle = handleAt(event->position());
        if (m_draggedHandle >= 0) {
            setCursor(Qt::CrossCursor);
            update();
            return;
        }
    }
    if (event->button() == Qt::LeftButton) {
        m_dragging = true;
        m_dragFrom = event->position();
        setCursor(Qt::ClosedHandCursor);
    }
}

void ImageView::mouseMoveEvent(QMouseEvent *event)
{
    if (m_draggedHandle >= 0) {
        const QPointF p = toImage(event->position());
        m_corners.p[m_draggedHandle] = {std::clamp(p.x(), 0.0, double(m_image.width() - 1)),
                                        std::clamp(p.y(), 0.0, double(m_image.height() - 1))};
        update();
        emit cardGridChanged();
        return;
    }
    if (!m_dragging)
        return;
    m_center -= (event->position() - m_dragFrom) / (m_zoom / devicePixelRatioF());
    m_dragFrom = event->position();
    clampCenter();
    update();
}

void ImageView::mouseReleaseEvent(QMouseEvent *)
{
    if (m_draggedHandle >= 0) {
        m_draggedHandle = -1;
        update();
    }
    m_dragging = false;
    unsetCursor();
}
