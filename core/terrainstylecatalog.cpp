/**
 * @file terrainstylecatalog.cpp
 * @brief Implementation of TerrainStyleCatalog.
 */

#include "terrainstylecatalog.h"

namespace TerrainStyleCatalog {

const QVector<TerrainStyle> &all()
{
    static const QVector<TerrainStyle> styles = {
        { QStringLiteral("mountain"),     QStringLiteral("Горы"),                  QColor(179, 128, 26) },
        { QStringLiteral("hill"),         QStringLiteral("Холмы"),                 QColor(230, 204, 77) },
        { QStringLiteral("plain"),        QStringLiteral("Равнина"),               QColor(128, 204, 77) },
        { QStringLiteral("basin"),        QStringLiteral("Низина"),                QColor(51, 51, 153) },
        { QStringLiteral("volcanic"),     QStringLiteral("Вулканическая равнина"), QColor(77, 77, 77) },
        { QStringLiteral("desert"),       QStringLiteral("Пустыня"),               QColor(230, 204, 102) },
        { QStringLiteral("desert_ridge"), QStringLiteral("Пустынные гребни"),      QColor(204, 153, 51) },
        { QStringLiteral("superflat"),    QStringLiteral("Суперплоскость"),        QColor(204, 204, 204) },
    };
    return styles;
}

QColor colorFor(const QString &id)
{
    for (const TerrainStyle &s : all()) {
        if (s.id == id) {
            return s.color;
        }
    }
    return QColor(128, 128, 128);
}

QString displayName(const QString &id)
{
    for (const TerrainStyle &s : all()) {
        if (s.id == id) {
            return s.nameRu;
        }
    }
    return id;
}

}  // namespace TerrainStyleCatalog
