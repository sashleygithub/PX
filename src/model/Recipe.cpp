#include "model/Recipe.h"

#include "model/ProfileFile.h"

QJsonObject Recipe::toJson() const
{
    QJsonObject json;
    json["format"] = kFormatVersion;
    json["source"] = sourcePath;
    if (hasProfile) {
        QJsonObject profileJson = ProfileFile::toJson(profile);
        profileJson["name"] = profileName;
        json["profile"] = profileJson;
    }
    return json;
}

Recipe Recipe::fromJson(const QJsonObject &json)
{
    Recipe recipe;
    recipe.sourcePath = json["source"].toString();
    const QJsonObject profileJson = json["profile"].toObject();
    if (!profileJson.isEmpty() && ProfileFile::fromJson(profileJson, recipe.profile)) {
        recipe.hasProfile = true;
        recipe.profileName = profileJson["name"].toString();
    }
    return recipe;
}
