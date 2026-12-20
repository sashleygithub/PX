#include "model/Recipe.h"

QJsonObject Recipe::toJson() const
{
    QJsonObject json;
    json["format"] = kFormatVersion;
    json["source"] = sourcePath;
    return json;
}

Recipe Recipe::fromJson(const QJsonObject &json)
{
    Recipe recipe;
    recipe.sourcePath = json["source"].toString();
    return recipe;
}
