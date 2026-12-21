// Tests of the engine: the Image buffer and the colour formulas.
//
// Qt Test idiom: each private slot of the class is one test; QCOMPARE(actual, expected)
// and QVERIFY(condition) report a failure and end that test.

#include "engine/CameraProfile.h"
#include "engine/ColorChecker.h"
#include "engine/ColorManagement.h"
#include "engine/ColorMath.h"
#include "engine/Image.h"
#include "engine/RawDecoder.h"
#include "engine/TiffFile.h"

#include <QFile>
#include <QTemporaryDir>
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
    void srgbToWorking();
    void tiffRoundTrip();
    void tiffRejectsOthers();
    void rawRejectsOthers();
    void rawDecodes();
    void matrices();
    void labRoundTrip();
    void deltaE2000();
    void cardGrid();
    void developClipsToWhite();
    void fitRecoversProfile();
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

void TestEngine::srgbToWorking()
{
    // sRGB white, black and middle gray (118) become neutral linear ProPhoto values.
    const unsigned char pixels[] = {255, 255, 255, 0, 0, 0, 118, 118, 118};
    Image out;
    QString error;
    QVERIFY(ColorManagement::toWorking(pixels, 3, 1, sizeof pixels, 8, QByteArray(), out, &error));
    for (int c = 0; c < 3; ++c) {
        QVERIFY(near(out.pixel(0, 0)[c], 1.0f, 0.002f));
        QVERIFY(near(out.pixel(1, 0)[c], 0.0f, 0.002f));
        QVERIFY(near(out.pixel(2, 0)[c], ColorMath::srgbDecode(118.0f / 255.0f), 0.002f));
    }
}

void TestEngine::tiffRoundTrip()
{
    // An image with a gradient and a saturated colour, written and read back, comes
    // back within one step of 16 bits (more near black, where ROMM's curve is steep).
    Image image(37, 23);   // odd sizes, to catch row arithmetic
    for (int y = 0; y < image.height(); ++y)
        for (int x = 0; x < image.width(); ++x) {
            float *p = image.pixel(x, y);
            p[0] = x / 36.0f;
            p[1] = y / 22.0f;
            p[2] = (x + y) % 2 ? 0.8f : 0.02f;
        }
    QTemporaryDir dir;   // deleted, with its files, when the test ends
    const QString path = dir.filePath("round.tif");
    QString error;
    QVERIFY2(TiffFile::write16(image, path, &error), qPrintable(error));

    Image back;
    QVERIFY2(TiffFile::read(path, back, &error), qPrintable(error));
    QCOMPARE(back.width(), image.width());
    QCOMPARE(back.height(), image.height());
    for (int y = 0; y < image.height(); ++y)
        for (int x = 0; x < image.width(); ++x)
            for (int c = 0; c < 3; ++c)
                QVERIFY2(near(back.pixel(x, y)[c], image.pixel(x, y)[c], 0.0005f),
                         qPrintable(QString("pixel %1,%2 channel %3").arg(x).arg(y).arg(c)));
}

void TestEngine::tiffRejectsOthers()
{
    QTemporaryDir dir;
    QFile file(dir.filePath("not.tif"));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("This is a text file, not a TIFF.");
    file.close();
    Image out;
    QString error;
    QVERIFY(!TiffFile::read(file.fileName(), out, &error));
    QVERIFY(!error.isEmpty());
}

void TestEngine::rawRejectsOthers()
{
    QVERIFY(RawDecoder::isRawFile("DSC_1234.NEF"));
    QVERIFY(!RawDecoder::isRawFile("DSC_1234.tif"));
    QTemporaryDir dir;
    QFile file(dir.filePath("fake.nef"));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("Not a raw file at all.");
    file.close();
    RawImage out;
    QString error;
    QVERIFY(!RawDecoder::decode(file.fileName(), out, &error));
    QVERIFY(!error.isEmpty());
}

// A real NEF is too large for the repository, so this test runs only when the
// environment variable PX_TEST_NEF names one: PX_TEST_NEF=~/Pictures/DSC_1234.NEF ctest
void TestEngine::rawDecodes()
{
    const QString path = qEnvironmentVariable("PX_TEST_NEF");
    if (path.isEmpty())
        QSKIP("Set PX_TEST_NEF to a NEF file to test raw decoding.");
    RawImage raw;
    QString error;
    QVERIFY2(RawDecoder::decode(path, raw, &error), qPrintable(error));
    QVERIFY(raw.camera.width() > 1000 && raw.camera.height() > 1000);
    QVERIFY(!raw.cameraProfile.camera.isEmpty());
    QCOMPARE(raw.cameraProfile.whiteBalance[1], 1.0);   // green is the reference
    Image out;
    develop(raw.camera, raw.cameraProfile, out);
    // Linear values: most of a normally exposed photo lies well below 1.
    double sum = 0;
    for (int x = 0; x < out.width(); ++x)
        sum += out.pixel(x, out.height() / 2)[1];
    const double mean = sum / out.width();
    QVERIFY(mean > 0.0 && mean < 1.0);
}

void TestEngine::matrices()
{
    using namespace ColorMath;
    const Matrix3 a{{{2, 1, 0}, {0, 3, 1}, {1, 0, 4}}};
    const Matrix3 product = multiply(a, inverse(a));
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 3; ++c)
            QVERIFY(near(float(product.m[r][c]), r == c ? 1.0f : 0.0f));
    // White stays white from sRGB to ProPhoto: each row sums to 1.
    const Vec3 white = apply(srgbToProphoto(), Vec3{{1, 1, 1}});
    for (double v : white.v)
        QVERIFY(near(float(v), 1.0f, 1e-3f));
}

void TestEngine::labRoundTrip()
{
    using namespace ColorMath;
    // ProPhoto white is D50 white: L 100, a 0, b 0.
    const Vec3 lab = xyzToLab(apply(prophotoToXyz(), Vec3{{1, 1, 1}}));
    QVERIFY(near(float(lab.v[0]), 100.0f, 0.01f));
    QVERIFY(near(float(lab.v[1]), 0.0f, 0.05f));
    QVERIFY(near(float(lab.v[2]), 0.0f, 0.05f));
    for (int i = 0; i < ColorChecker::kPatches; ++i) {
        const Vec3 card = ColorChecker::referenceLab(i);
        const Vec3 back = xyzToLab(labToXyz(card));
        QVERIFY(ColorMath::deltaE2000(card, back) < 1e-6);
    }
}

void TestEngine::deltaE2000()
{
    using ColorMath::Vec3;
    // Pairs from Sharma, Wu and Dalal's test data for CIEDE2000.
    QCOMPARE(ColorMath::deltaE2000(Vec3{{50, 0, 0}}, Vec3{{50, 0, 0}}), 0.0);
    QVERIFY(near(float(ColorMath::deltaE2000(Vec3{{50.0, 2.6772, -79.7751}},
                                             Vec3{{50.0, 0.0, -82.7485}})), 2.0425f, 1e-4f));
    QVERIFY(near(float(ColorMath::deltaE2000(Vec3{{50.0, 3.1571, -77.2803}},
                                             Vec3{{50.0, 0.0, -82.7485}})), 2.8615f, 1e-4f));
    QVERIFY(near(float(ColorMath::deltaE2000(Vec3{{50.0, 2.5, 0.0}},
                                             Vec3{{50.0, 0.0, -2.5}})), 4.3065f, 1e-4f));
}

void TestEngine::cardGrid()
{
    // A card seen at an angle: the corner patches land on the four handles.
    ColorChecker::Corners corners{{{100, 100}, {700, 120}, {690, 480}, {110, 500}}};
    const ColorChecker::Point topRight = ColorChecker::gridToImage(corners, 5, 0);
    const ColorChecker::Point bottomLeft = ColorChecker::gridToImage(corners, 0, 3);
    QVERIFY(near(float(topRight.x), 700.0f, 1e-3f) && near(float(topRight.y), 120.0f, 1e-3f));
    QVERIFY(near(float(bottomLeft.x), 110.0f, 1e-3f) && near(float(bottomLeft.y), 500.0f, 1e-3f));
    // Square on: patches are evenly spaced.
    ColorChecker::Corners square{{{0, 0}, {500, 0}, {500, 300}, {0, 300}}};
    const ColorChecker::Point p = ColorChecker::gridToImage(square, 2, 1);
    QVERIFY(near(float(p.x), 200.0f, 1e-3f) && near(float(p.y), 100.0f, 1e-3f));
}

void TestEngine::developClipsToWhite()
{
    CameraProfile profile;
    profile.whiteBalance[0] = 2.0;
    profile.whiteBalance[2] = 1.5;
    Image camera(2, 1);
    camera.pixel(0, 0)[0] = camera.pixel(0, 0)[1] = camera.pixel(0, 0)[2] = 1.0f;   // clipped
    camera.pixel(1, 0)[0] = 0.1f;   // dark: balanced, not clipped
    camera.pixel(1, 0)[1] = 0.2f;
    camera.pixel(1, 0)[2] = 0.1f;
    Image out;
    develop(camera, profile, out);
    for (int c = 0; c < 3; ++c)
        QVERIFY(near(out.pixel(0, 0)[c], 1.0f));   // white, not pink
    QVERIFY(near(out.pixel(1, 0)[0], 0.2f) && near(out.pixel(1, 0)[2], 0.15f));
}

void TestEngine::fitRecoversProfile()
{
    // Make up a camera: its colours are the card's, through the inverse of a known
    // matrix and white balance, at half exposure. The fit should find them again.
    using namespace ColorMath;
    const Matrix3 truth{{{1.30, -0.20, -0.10}, {-0.15, 1.25, -0.10}, {0.05, -0.35, 1.30}}};
    const double wb[3] = {2.1, 1.0, 1.4};
    const Matrix3 toCamera = inverse(truth);
    ColorChecker::Sample samples[ColorChecker::kPatches];
    for (int i = 0; i < ColorChecker::kPatches; ++i) {
        const Vec3 target = apply(xyzToProphoto(), labToXyz(ColorChecker::referenceLab(i)));
        const Vec3 balanced = apply(toCamera, target);
        for (int c = 0; c < 3; ++c)
            samples[i].rgb.v[c] = 0.5 * balanced.v[c] / wb[c];
        samples[i].spread = 0.0;
        samples[i].clipped = false;
    }
    const ProfileFit fit = fitProfile(samples, "Test camera");
    QVERIFY(fit.ok);
    // The card's grays are not perfectly neutral, so the fit is close, not exact.
    QVERIFY2(fit.meanDeltaE < 0.7, qPrintable(QString::number(fit.meanDeltaE)));
    QVERIFY(near(float(fit.profile.whiteBalance[0]), 2.1f, 0.05f));
    QVERIFY(near(float(fit.profile.whiteBalance[2]), 1.4f, 0.05f));
    // A wrong profile measures worse.
    CameraProfile wrong;
    wrong.whiteBalance[0] = 2.1;
    wrong.whiteBalance[2] = 1.4;
    QVERIFY(evaluateProfile(samples, wrong).meanDeltaE > fit.meanDeltaE + 1.0);
}

QTEST_GUILESS_MAIN(TestEngine)   // a main() with no GUI: the engine has none
#include "test_engine.moc"
