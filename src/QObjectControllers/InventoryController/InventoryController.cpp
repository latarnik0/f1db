#include "InventoryController.hpp"
#include "QObjectControllers/NameLookup.hpp"
#include <QVariantMap>

InventoryController::InventoryController(QueryHandler& queryHandler, QObject* parent)
    : QObject(parent)
    , m_queryHandler(queryHandler)
{
    refresh();
}

QVariantList InventoryController::parts() const
{
    return m_parts;
}

QVariantList InventoryController::criticalWearParts() const
{
    return m_criticalWearParts;
}

QString InventoryController::criticalWearStatus() const
{
    return m_criticalWearStatus;
}

QString InventoryController::statusMessage() const
{
    return m_statusMessage;
}

void InventoryController::refresh()
{
    setParts(m_queryHandler.getAllParts());
}

bool InventoryController::addPart(const QString& name, const QString& category, int stockQuantity, double wearPercent)
{
    if(name.trimmed().isEmpty() || category.trimmed().isEmpty())
    {
        setStatusMessage(QStringLiteral("Name and category required"));
        return false;
    }

    if(stockQuantity < 0)
    {
        setStatusMessage(QStringLiteral("Stock must be >= 0"));
        return false;
    }

    if(wearPercent < 0.0 || wearPercent > 100.0)
    {
        setStatusMessage(QStringLiteral("Wear must be 0..100"));
        return false;
    }

    const int newId = m_queryHandler.addPart(
        name.trimmed().toStdString(),
        category.trimmed().toStdString(),
        stockQuantity,
        wearPercent);

    if(newId < 0)
    {
        setStatusMessage(QStringLiteral("Failed to add part"));
        return false;
    }
    refresh();
    setStatusMessage(QStringLiteral("Added %1 to the warehouse").arg(name.trimmed()));
    return true;
}

bool InventoryController::updatePartWear(int partId, double wearPercent)
{
    const QString partName = nameOr(nameForId(m_parts, partId), QStringLiteral("that part"));
    if(partId <= 0)
    {
        setStatusMessage(QStringLiteral("Select a part"));
        return false;
    }

    if(wearPercent < 0.0 || wearPercent > 100.0)
    {
        setStatusMessage(QStringLiteral("Wear must be 0..100"));
        return false;
    }

    if(!m_queryHandler.updatePartWear(partId, wearPercent))
    {
        setStatusMessage(QStringLiteral("Could not update wear for %1").arg(partName));
        return false;
    }
    refresh();
    setStatusMessage(QStringLiteral("Updated wear for %1").arg(partName));
    return true;
}

bool InventoryController::updatePart(int partId, const QString& name, const QString& category, int stockQuantity, double wearPercent)
{
    const QString partName = nameOr(name.trimmed(), nameOr(nameForId(m_parts, partId), QStringLiteral("that part")));
    if(partId <= 0)
    {
        setStatusMessage(QStringLiteral("Select a part"));
        return false;
    }
    if(name.trimmed().isEmpty() || category.trimmed().isEmpty())
    {
        setStatusMessage(QStringLiteral("Name and category required"));
        return false;
    }
    if(stockQuantity < 0)
    {
        setStatusMessage(QStringLiteral("Stock must be >= 0"));
        return false;
    }
    if(wearPercent < 0.0 || wearPercent > 100.0)
    {
        setStatusMessage(QStringLiteral("Wear must be 0..100"));
        return false;
    }
    if(!m_queryHandler.updatePart(partId, name.trimmed().toStdString(), category.trimmed().toStdString(), stockQuantity, wearPercent))
    {
        setStatusMessage(QStringLiteral("Could not update %1").arg(partName));
        return false;
    }
    refresh();
    setStatusMessage(QStringLiteral("Updated %1").arg(partName));
    return true;
}

bool InventoryController::removePart(int partId)
{
    const QString partName = nameOr(nameForId(m_parts, partId), QStringLiteral("that part"));
    if(!m_queryHandler.deletePart(partId))
    {
        setStatusMessage(QStringLiteral("Could not delete %1 — it may still be installed on a car").arg(partName));
        return false;
    }
    refresh();
    setStatusMessage(QStringLiteral("Deleted %1 from the warehouse").arg(partName));
    return true;
}

void InventoryController::filterByCategory(const QString& category)
{
    if(category.trimmed().isEmpty())
    {
        refresh();
        setStatusMessage(QStringLiteral("Showing the whole warehouse"));
        return;
    }
    setParts(m_queryHandler.getPartByCategory(category.trimmed().toStdString()));
    setStatusMessage(QStringLiteral("Category %1: %2 in the warehouse")
                         .arg(category.trimmed())
                         .arg(m_parts.size()));
}

void InventoryController::queryInstalledPartsWear(double minWear, const QString& category)
{
    if(category.trimmed().isEmpty())
    {
        setCriticalWearParts({});
        setCriticalWearStatus(QStringLiteral("Choose a part category, for example AERO"));
        return;
    }

    const std::vector<CriticalWearPart> rows =
        m_queryHandler.queryInstalledPartsWear(minWear, category.trimmed().toStdString());
    setCriticalWearParts(rows);
    if(m_criticalWearParts.isEmpty())
    {
        setCriticalWearStatus(QStringLiteral("No mounted %1 parts with warehouse wear at least %2%")
                                  .arg(category.trimmed())
                                  .arg(minWear));
    }
    else
    {
        setCriticalWearStatus(QStringLiteral("%1 part(s) — click a row to open Parts").arg(m_criticalWearParts.size()));
    }
}

void InventoryController::setStatusMessage(const QString& message)
{
    if(m_statusMessage == message)
    {
        return;
    }
    m_statusMessage = message;
    emit statusMessageChanged();
}

void InventoryController::setCriticalWearStatus(const QString& message)
{
    if(m_criticalWearStatus == message)
    {
        return;
    }
    m_criticalWearStatus = message;
    emit criticalWearStatusChanged();
}

void InventoryController::setParts(const std::vector<Part>& parts)
{
    m_parts.clear();
    m_parts.reserve(static_cast<int>(parts.size()));

    for(const Part& part : parts)
    {
        m_parts.append(QVariantMap{
            {QStringLiteral("id"), part.id},
            {QStringLiteral("name"), QString::fromStdString(part.name)},
            {QStringLiteral("category"), QString::fromStdString(part.category)},
            {QStringLiteral("stockQuantity"), part.stockQuantity},
            {QStringLiteral("wearPercent"), part.wearPercent},
        });
    }
    emit partsChanged();
}

void InventoryController::setCriticalWearParts(const std::vector<CriticalWearPart>& parts)
{
    m_criticalWearParts.clear();
    m_criticalWearParts.reserve(static_cast<int>(parts.size()));

    for(const CriticalWearPart& part : parts)
    {
        m_criticalWearParts.append(QVariantMap{
            {QStringLiteral("name"), QString::fromStdString(part.name)},
            {QStringLiteral("wearPercentage"), part.wearPercentage},
            {QStringLiteral("chassisCode"), QString::fromStdString(part.chassisCode)},
        });
    }
    emit criticalWearPartsChanged();
}
