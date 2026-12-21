// Tests of the model: the recipe and its JSON.

#include "model/ProfileFile.h"
#include "model/Recipe.h"

#include <QTemporaryDir>
#include <QTest>

class TestModel : public QObject
{
    Q_OBJECT

private slots:
    void recipeRoundTrip();
    void profileRoundTrip();
};

void TestModel::recipeRoundTrip()
{
    Recipe recipe;
    recipe.sourcePath = "/Photos/2026/DSC_1234.NEF";
    const QJsonObject json = recipe.toJson();
    QCOMPARE(json["format"].toInt(), Recipe::kFormatVersion);

    const Recipe back = Recipe::fromJson(json);
    QCOMPARE(back.sourcePath, recipe.sourcePath);
}

void TestModel::profileRoundTrip()
{
    CameraProfile profile;
    profile.camera = "Nikon D5600";
    profile.whiteBalance[0] = 2.189;
    profile.whiteBalance[2] = 1.306;
    profile.matrix = ColorMath::Matrix3{{{0.86, 0.14, 0.0}, {0.0, 1.37, -0.37}, {0.01, -0.24, 1.23}}};

    // On its own, as a .pxprofile file.
    QTemporaryDir dir;
    const QString path = dir.filePath("card.pxprofile");
    QString error;
    QVERIFY2(ProfileFile::save(profile, path, &error), qPrintable(error));
    CameraProfile back;
    QVERIFY2(ProfileFile::load(path, back, &error), qPrintable(error));
    QCOMPARE(back.camera, profile.camera);
    QCOMPARE(back.whiteBalance[2], profile.whiteBalance[2]);
    QCOMPARE(back.matrix.m[1][2], profile.matrix.m[1][2]);

    // Inside a recipe.
    Recipe recipe;
    recipe.hasProfile = true;
    recipe.profile = profile;
    recipe.profileName = "card.pxprofile";
    const Recipe fromJson = Recipe::fromJson(recipe.toJson());
    QVERIFY(fromJson.hasProfile);
    QCOMPARE(fromJson.profileName, recipe.profileName);
    QCOMPARE(fromJson.profile.matrix.m[2][1], profile.matrix.m[2][1]);
    QVERIFY(!Recipe::fromJson(Recipe().toJson()).hasProfile);
}

QTEST_GUILESS_MAIN(TestModel)
#include "test_model.moc"
