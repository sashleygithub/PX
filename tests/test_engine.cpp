// Tests of the engine: the Image buffer and the colour formulas.
//
// Qt Test idiom: each private slot of the class is one test; QCOMPARE(actual, expected)
// and QVERIFY(condition) report a failure and end that test.

#include "engine/ColorMath.h"
#include "engine/Image.h"

#include <QTest>

#include <cmath>

class TestEngine : public QObject
{
    Q_OBJECT

private slots:
    void emptyImage();
    void pixelLayout();
    void srgbCurve();
    void prophotoCurve();
};

void TestEngine::emptyImage()
{
    Image image;
    QVERIFY(image.isNull());
    QVERIFY(Image(-3, 5).isNull());
}

void TestEngine::pixelLayout()
{
    Image image(4, 3);
    QCOMPARE(image.width(), 4);
    QCOMPARE(image.height(), 3);
    QCOMPARE(image.pixel(3, 2)[2], 0.0f);   // starts black

    image.fill(0.1f, 0.2f, 0.3f);
    image.pixel(2, 1)[0] = 0.9f;
    // Interleaved rows: pixel (2, 1) is 4 + 2 pixels in, 3 floats each.
    QCOMPARE(image.row(1)[2 * 3], 0.9f);
    QCOMPARE(image.pixel(0, 0) + (1 * 4 + 2) * 3, image.pixel(2, 1));
    QCOMPARE(image.pixel(3, 2)[1], 0.2f);
}

static bool near(float a, float b, float tolerance = 1e-5f)
{
    return std::fabs(a - b) <= tolerance;
}

void TestEngine::srgbCurve()
{
    using namespace ColorMath;   // so srgbEncode needs no ColorMath:: prefix here
    QCOMPARE(srgbEncode(0.0f), 0.0f);
    QVERIFY(near(srgbEncode(1.0f), 1.0f));
    // Middle gray, 18% reflectance, encodes to 117.65 of 255, shown as 118.
    QVERIFY(near(srgbEncode(0.18f) * 255.0f, 117.65f, 0.01f));
    for (float v = 0.0f; v <= 1.0f; v += 0.01f)
        QVERIFY(near(srgbDecode(srgbEncode(v)), v));
}

void TestEngine::prophotoCurve()
{
    using namespace ColorMath;
    QVERIFY(near(prophotoEncode(1.0f), 1.0f));
    QVERIFY(near(prophotoEncode(0.18f), std::pow(0.18f, 1.0f / 1.8f)));
    for (float v = 0.0f; v <= 1.0f; v += 0.01f)
        QVERIFY(near(prophotoDecode(prophotoEncode(v)), v));
}

QTEST_GUILESS_MAIN(TestEngine)   // a main() with no GUI: the engine has none
#include "test_engine.moc"
