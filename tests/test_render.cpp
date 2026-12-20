// Tests of the render layer: from working pixels to screen pixels.

#include "engine/Image.h"
#include "render/DisplayImage.h"

#include <QTest>

class TestRender : public QObject
{
    Q_OBJECT

private slots:
    void displayImage();
};

void TestRender::displayImage()
{
    Image image(2, 1);
    image.pixel(0, 0)[0] = 0.18f;   // middle gray in red
    image.pixel(1, 0)[1] = 4.0f;    // brighter than white in green: clipped
    const QImage out = toDisplayImage(image);
    QCOMPARE(out.size(), QSize(2, 1));
    QCOMPARE(qRed(out.pixel(0, 0)), 118);
    QCOMPARE(qGreen(out.pixel(0, 0)), 0);
    QCOMPARE(qGreen(out.pixel(1, 0)), 255);
}

QTEST_MAIN(TestRender)
#include "test_render.moc"
