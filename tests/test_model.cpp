// Tests of the model: the recipe and its JSON.

#include "model/Recipe.h"

#include <QTest>

class TestModel : public QObject
{
    Q_OBJECT

private slots:
    void recipeRoundTrip();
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

QTEST_GUILESS_MAIN(TestModel)
#include "test_model.moc"
