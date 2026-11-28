#include "VehicleController.hpp"
#include "QObjectControllers/NameLookup.hpp"
#include <QVariantMap>

VehicleController::VehicleController(QueryHandler& queryHandler, QObject* parent)
    : QObject(parent)
    , m_queryHandler(queryHandler)
{
    refresh();
}

QVariantList VehicleController::vehicles() const
{
    return m_vehicles;
}

QVariantMap VehicleController::selectedSetup() const
{
    return m_selectedSetup;
}

QVariantList VehicleController::installedParts() const
{
    return m_installedParts;
}

QVariantList VehicleController::setupComparison() const
{
    return m_setupComparison;
}

QVariantMap VehicleController::comparisonMeta() const
{
    return m_comparisonMeta;
}

QString VehicleController::statusMessage() const
{
    return m_statusMessage;
}

void VehicleController::refresh()
{
    setVehicles(m_queryHandler.getAllVehicles());
    setSelectedSetup({});
    setInstalledParts({});
}

bool VehicleController::addVehicle(const QString& chassisCode)
{
    if(chassisCode.trimmed().isEmpty())
    {
        setStatusMessage(QStringLiteral("Chassis code required"));
        return false;
    }

    const int newId = m_queryHandler.addVehicle(chassisCode.trimmed().toStdString());

    if(newId < 0)
    {
        setStatusMessage(QStringLiteral("Failed to add vehicle"));
        return false;
    }
    refresh();
    setStatusMessage(QStringLiteral("Added car %1").arg(chassisCode.trimmed()));
    return true;
}

bool VehicleController::removeVehicle(int vehicleId)
{
    const QString chassis = nameOr(nameForId(m_vehicles, vehicleId, QStringLiteral("chassisCode")),
                                   QStringLiteral("that car"));
    if(!m_queryHandler.deleteVehicle(vehicleId))
    {
        setStatusMessage(QStringLiteral("Cannot delete %1 — delete its runs first").arg(chassis));
        return false;
    }
    refresh();
    setStatusMessage(QStringLiteral("Deleted %1").arg(chassis));
    return true;
}

bool VehicleController::setRunSetup(int runId, double frontWingAngle, double rearWingAngle, double brakeBias, double suspensionStiffness)
{
    if(runId <= 0)
    {
        setStatusMessage(QStringLiteral("Select a run first. Setup is stored on the run, not on the car."));
        return false;
    }

    if(!m_queryHandler.setRunSetup(
            runId,
            frontWingAngle,
            rearWingAngle,
            brakeBias,
            suspensionStiffness))
    {
        setStatusMessage(QStringLiteral("Could not save setup for this run"));
        return false;
    }

    loadSetup(runId);
    setStatusMessage(QStringLiteral("Saved setup for this run"));
    return true;
}

void VehicleController::loadSetup(int runId)
{
    const VehicleSetup setup = m_queryHandler.getRunSetup(runId);

    if(setup.id <= 0 || setup.runId <= 0)
    {
        setSelectedSetup({});
        setStatusMessage(QStringLiteral("No setup saved on this run yet"));
        return;
    }

    setSelectedSetup(QVariantMap{
        {QStringLiteral("id"), setup.id},
        {QStringLiteral("runId"), setup.runId},
        {QStringLiteral("frontWingAngle"), setup.frontWingAngle},
        {QStringLiteral("rearWingAngle"), setup.rearWingAngle},
        {QStringLiteral("brakeBias"), setup.brakeBias},
        {QStringLiteral("suspensionStiffness"), setup.suspensionStiffness},
    });
    setStatusMessage(QString());
}

void VehicleController::compareSetups(int runIdA, int runIdB)
{
    if(runIdA <= 0 || runIdB <= 0)
    {
        setSetupComparison({});
        setComparisonMeta({});
        setStatusMessage(QStringLiteral("Select two runs to compare"));
        return;
    }

    const SetupComparison comparison = m_queryHandler.compareRunSetups(runIdA, runIdB);

    setComparisonMeta(QVariantMap{
        {QStringLiteral("runIdA"), comparison.runIdA},
        {QStringLiteral("runIdB"), comparison.runIdB},
        {QStringLiteral("validA"), comparison.validA},
        {QStringLiteral("validB"), comparison.validB},
    });

    if(!comparison.validA || !comparison.validB)
    {
        setSetupComparison({});
        if(!comparison.validA && !comparison.validB)
        {
        setStatusMessage(QStringLiteral("Neither run has a saved setup"));
        }
        else if(!comparison.validA)
        {
            setStatusMessage(QStringLiteral("The first run has no saved setup"));
        }
        else
        {
            setStatusMessage(QStringLiteral("The second run has no saved setup"));
        }
        return;
    }

    auto row = [](const QString& parameter, const SetupParamDelta& param) {
        return QVariantMap{
            {QStringLiteral("parameter"), parameter},
            {QStringLiteral("valueA"), param.valueA},
            {QStringLiteral("valueB"), param.valueB},
            {QStringLiteral("delta"), param.delta},
        };
    };

    setSetupComparison(QVariantList{
        row(QStringLiteral("Front wing °"), comparison.frontWingAngle),
        row(QStringLiteral("Rear wing °"), comparison.rearWingAngle),
        row(QStringLiteral("Brake bias %"), comparison.brakeBias),
        row(QStringLiteral("Suspension"), comparison.suspensionStiffness),
    });
    setStatusMessage(QStringLiteral("Compared front wing, rear wing, brake bias and suspension"));
}

bool VehicleController::installPart(int vehicleId, int partId)
{
    const Part part = m_queryHandler.getPartById(partId);
    const QString partName = nameOr(QString::fromStdString(part.name), QStringLiteral("that part"));
    const QString chassis = nameOr(nameForId(m_vehicles, vehicleId, QStringLiteral("chassisCode")),
                                   QStringLiteral("that car"));

    if(vehicleId <= 0 || partId <= 0)
    {
        setStatusMessage(QStringLiteral("Select a car and a part"));
        return false;
    }

    if(!m_queryHandler.installPartOnVehicle(vehicleId, partId))
    {
        setStatusMessage(QStringLiteral("Could not install %1 on %2. Check stock, or whether it is already on the car.")
                             .arg(partName, chassis));
        return false;
    }

    loadInstalledParts(vehicleId);
    setStatusMessage(QStringLiteral("Installed %1 on %2. Stock decreased by 1.").arg(partName, chassis));
    return true;
}

bool VehicleController::removePart(int vehicleId, int partId)
{
    const QString partName = nameOr(nameForId(m_installedParts, partId, QStringLiteral("name"), QStringLiteral("partId")),
                                    QStringLiteral("that part"));
    const QString chassis = nameOr(nameForId(m_vehicles, vehicleId, QStringLiteral("chassisCode")),
                                   QStringLiteral("that car"));

    if(vehicleId <= 0 || partId <= 0)
    {
        setStatusMessage(QStringLiteral("Select a car and a part"));
        return false;
    }

    if(!m_queryHandler.removePartFromVehicle(vehicleId, partId))
    {
        setStatusMessage(QStringLiteral("Could not remove %1 from %2").arg(partName, chassis));
        return false;
    }

    loadInstalledParts(vehicleId);
    setStatusMessage(QStringLiteral("Removed %1 from %2. Stock increased by 1.").arg(partName, chassis));
    return true;
}

bool VehicleController::updateInstalledPartWear(int vehicleId, int partId, double wearPercent)
{
    if(vehicleId <= 0 || partId <= 0)
    {
        setStatusMessage(QStringLiteral("Select a car and a part"));
        return false;
    }
    if(wearPercent < 0.0 || wearPercent > 100.0)
    {
        setStatusMessage(QStringLiteral("Wear must be 0..100"));
        return false;
    }
    if(!m_queryHandler.updateInstalledPartWear(vehicleId, partId, wearPercent))
    {
        setStatusMessage(QStringLiteral("Failed to update installed wear"));
        return false;
    }
    loadInstalledParts(vehicleId);
    setStatusMessage(QStringLiteral("Updated wear on the installed part"));
    return true;
}

void VehicleController::loadInstalledParts(int vehicleId)
{
    setInstalledParts(m_queryHandler.getVehicleWithInstalledParts(vehicleId));
}

void VehicleController::setStatusMessage(const QString& message)
{
    if(m_statusMessage == message)
    {
        return;
    }
    m_statusMessage = message;
    emit statusMessageChanged();
}

void VehicleController::setVehicles(const std::vector<Vehicle>& vehicles)
{
    m_vehicles.clear();
    m_vehicles.reserve(static_cast<int>(vehicles.size()));

    for(const Vehicle& vehicle : vehicles)
    {
        m_vehicles.append(QVariantMap{
            {QStringLiteral("id"), vehicle.id},
            {QStringLiteral("chassisCode"), QString::fromStdString(vehicle.chassisCode)},
        });
    }
    emit vehiclesChanged();
}

void VehicleController::setSelectedSetup(const QVariantMap& setup)
{
    if(m_selectedSetup == setup)
    {
        return;
    }
    m_selectedSetup = setup;
    emit selectedSetupChanged();
}

void VehicleController::setInstalledParts(const std::vector<InstalledPart>& parts)
{
    m_installedParts.clear();
    m_installedParts.reserve(static_cast<int>(parts.size()));

    for(const InstalledPart& part : parts)
    {
        m_installedParts.append(QVariantMap{
            {QStringLiteral("partId"), part.partId},
            {QStringLiteral("name"), QString::fromStdString(part.name)},
            {QStringLiteral("category"), QString::fromStdString(part.category)},
            {QStringLiteral("installedAt"), QString::fromStdString(part.installedAt)},
            {QStringLiteral("wearPercent"), part.wearPercent},
            {QStringLiteral("serial"), QString::fromStdString(part.serial)},
        });
    }
    emit installedPartsChanged();
}

void VehicleController::setSetupComparison(const QVariantList& rows)
{
    if(m_setupComparison == rows)
    {
        return;
    }
    m_setupComparison = rows;
    emit setupComparisonChanged();
}

void VehicleController::setComparisonMeta(const QVariantMap& meta)
{
    if(m_comparisonMeta == meta)
    {
        return;
    }
    m_comparisonMeta = meta;
    emit comparisonMetaChanged();
}
