// ImageView: shows the photo, with zoom and pan.
//
// It draws a QImage already converted to the display's colour space. Zoom is in image
// pixels per screen pixel (device pixels, so 100% is one image pixel to one pixel of a
// Retina screen, as in Photoshop).

#pragma once

#include "engine/ColorChecker.h"

#include <QImage>
#include <QPointF>
#include <QWidget>

class ImageView : public QWidget
{
    Q_OBJECT

public:
    explicit ImageView(QWidget *parent = nullptr);

    void setImage(const QImage &image);   // keeps the zoom if the size is the same
    bool hasImage() const { return !m_image.isNull(); }

    double zoom() const { return m_zoom; }
    void zoomToFit();
    void zoomToActualPixels();
    void zoomIn();
    void zoomOut();

    // The ColorChecker grid: four handles the photographer drags onto the centres of
    // the card's corner patches, and the 24 sample areas they define.
    void showCardGrid(bool show);
    bool isCardGridShown() const { return m_gridShown; }
    ColorChecker::Corners cardCorners() const { return m_corners; }

// Qt idiom: a signal is a message the object sends to whoever connected to it, as with
// NSNotificationCenter, but checked by the compiler. moc writes the code behind it.
signals:
    void zoomChanged(double zoom);
    void cardGridChanged();

protected:
    // C++ idiom: `override` says this replaces the superclass's method of that name;
    // the compiler checks that there is one.
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    bool event(QEvent *event) override;   // for the trackpad's pinch

private:
    void setZoom(double zoom, QPointF anchor);   // keeps the image point under `anchor` still
    double fitZoom() const;
    QPointF toImage(QPointF widgetPoint) const;
    void clampCenter();
    QPointF toWidget(QPointF imagePoint) const;
    int handleAt(QPointF widgetPoint) const;   // -1 if none
    void paintCardGrid(QPainter &painter);

    QImage m_image;
    QImage m_reduced;          // m_image scaled down to the current zoom, when below 100%
    double m_zoom = 1.0;
    bool m_fit = true;         // follow the window's size
    QPointF m_center;          // the image point at the centre of the view
    QPointF m_dragFrom;
    bool m_dragging = false;

    bool m_gridShown = false;
    ColorChecker::Corners m_corners{};
    int m_draggedHandle = -1;
};
