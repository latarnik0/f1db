#pragma once

#include <QString>
#include <QVariant>
#include <QVariantList>
#include <QVariantMap>

inline QString nameForId(const QVariantList& rows,
                         int id,
                         const QString& field = QStringLiteral("name"),
                         const QString& idField = QStringLiteral("id"))
{
    for(const QVariant& row : rows)
    {
        const QVariantMap map = row.toMap();
        if(map.value(idField).toInt() == id)
        {
            return map.value(field).toString();
        }
    }
    return {};
}

inline QString nameOr(const QString& value, const QString& fallback)
{
    const QString trimmed = value.trimmed();
    return trimmed.isEmpty() ? fallback : trimmed;
}
