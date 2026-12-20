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
    // With no display profile the screen is taken to be sRGB.
    Image image(3, 1);
    image.fill(0.18f, 0.18f, 0.18f);   // middle gray
    image.pixel(1, 0)[0] = image.pixel(1, 0)[1] = image.pixel(1, 0)[2] = 4.0f;   // beyond white
    image.pixel(2, 0)[0] = image.pixel(2, 0)[1] = image.pixel(2, 0)[2] = 0.0f;   // black
    const QImage out = toDisplayImage(image);
    QCOMPARE(out.size(), QSize(3, 1));
    // Middle gray is 118 in sRGB; Little CMS may round it one either way.
    const QRgb gray = out.pixel(0, 0);
    QVERIFY(qAbs(qRed(gray) - 118) <= 1 && qGreen(gray) == qRed(gray) && qBlue(gray) == qRed(gray));
    QCOMPARE(out.pixel(1, 0), qRgb(255, 255, 255));   // clipped
    QCOMPARE(out.pixel(2, 0), qRgb(0, 0, 0));
}

QTEST_MAIN(TestRender)
#include "test_render.moc"
