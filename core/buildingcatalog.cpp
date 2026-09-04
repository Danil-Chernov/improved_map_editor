/**
 * @file buildingcatalog.cpp
 * @brief Implementation of BuildingCatalog.
 */

#include "buildingcatalog.h"

namespace BuildingCatalog {

const QVector<BuildingType> &all()
{
    static const QVector<BuildingType> types = {
        { QStringLiteral("SmallCity"),                QStringLiteral("Малый город") },
        { QStringLiteral("Alchemy Workshop"),         QStringLiteral("Алхимическая мастерская") },
        { QStringLiteral("Big Huge Salamander Nest"), QStringLiteral("Огромное гнездо саламандр") },
        { QStringLiteral("Camp"),                     QStringLiteral("Лагерь") },
        { QStringLiteral("Cave"),                     QStringLiteral("Пещера") },
        { QStringLiteral("Condottieri Outpost"),      QStringLiteral("Аванпост кондотьеров") },
        { QStringLiteral("Engraver"),                 QStringLiteral("Гравер") },
        { QStringLiteral("Glass Spire"),              QStringLiteral("Стеклянный шпиль") },
        { QStringLiteral("Heretic Hideaway"),         QStringLiteral("Убежище еретиков") },
        { QStringLiteral("Inn"),                      QStringLiteral("Таверна") },
        { QStringLiteral("Large Salamander Nest"),    QStringLiteral("Большое гнездо саламандр") },
        { QStringLiteral("Mining Company"),           QStringLiteral("Горнодобывающая компания") },
        { QStringLiteral("Oasis"),                    QStringLiteral("Оазис") },
        { QStringLiteral("Pantheon"),                 QStringLiteral("Пантеон") },
        { QStringLiteral("Power Plant"),              QStringLiteral("Электростанция") },
        { QStringLiteral("Reliquary"),                QStringLiteral("Реликварий") },
        { QStringLiteral("Salamander Nest"),          QStringLiteral("Гнездо саламандр") },
        { QStringLiteral("Sepulcher"),                QStringLiteral("Гробница") },
        { QStringLiteral("Shaman Stones"),            QStringLiteral("Камни шамана") },
        { QStringLiteral("Trading Post"),             QStringLiteral("Торговый пост") },
        { QStringLiteral("Transmuter"),               QStringLiteral("Трансмутатор") },
        { QStringLiteral("Treasure Hoard"),           QStringLiteral("Сокровищница") },
        { QStringLiteral("Vault"),                    QStringLiteral("Склеп") },
    };
    return types;
}

QString displayName(const QString &id)
{
    for (const BuildingType &type : all()) {
        if (type.id == id) {
            return type.nameRu;
        }
    }
    return id;
}

}  // namespace BuildingCatalog
