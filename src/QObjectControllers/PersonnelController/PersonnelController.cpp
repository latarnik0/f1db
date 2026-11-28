#include "PersonnelController.hpp"
#include "QObjectControllers/NameLookup.hpp"
#include <QVariantMap>

PersonnelController::PersonnelController(QueryHandler& queryHandler, QObject* parent)
    : QObject(parent)
    , m_queryHandler(queryHandler)
{
    refresh();
}

QVariantList PersonnelController::drivers() const
{
    return m_drivers;
}

QVariantList PersonnelController::engineers() const
{
    return m_engineers;
}

QString PersonnelController::statusMessage() const
{
    return m_statusMessage;
}

void PersonnelController::refresh()
{
    setDrivers(m_queryHandler.getAllDrivers());
    setEngineers(m_queryHandler.getAllEngineers());
}

bool PersonnelController::addDriver(const QString& firstName, const QString& lastName, int experienceLvl)
{
    if(firstName.trimmed().isEmpty() || lastName.trimmed().isEmpty())
    {
        setStatusMessage(QStringLiteral("First and last name required"));
        return false;
    }

    if(experienceLvl < 1 || experienceLvl > 5)
    {
        setStatusMessage(QStringLiteral("Experience must be from 1 to 5. 5 is the most experienced."));
        return false;
    }

    const int newId = m_queryHandler.addDriver(
        firstName.trimmed().toStdString(),
        lastName.trimmed().toStdString(),
        experienceLvl);

    if(newId < 0)
    {
        setStatusMessage(QStringLiteral("Failed to add driver"));
        return false;
    }
    refresh();
    setStatusMessage(QStringLiteral("Added driver %1 %2").arg(firstName.trimmed(), lastName.trimmed()));
    return true;
}

bool PersonnelController::removeDriver(int driverId)
{
    const QString driverName = nameOr(
        nameForId(m_drivers, driverId, QStringLiteral("firstName"))
            + QStringLiteral(" ")
            + nameForId(m_drivers, driverId, QStringLiteral("lastName")),
        QStringLiteral("that driver"));
    if(!m_queryHandler.deleteDriver(driverId))
    {
        setStatusMessage(QStringLiteral("Cannot delete %1 — delete their runs first").arg(driverName));
        return false;
    }
    refresh();
    setStatusMessage(QStringLiteral("Deleted %1").arg(driverName));
    return true;
}

bool PersonnelController::updateDriverExperience(int driverId, int newLvl)
{
    const QString driverName = nameOr(nameForId(m_drivers, driverId, QStringLiteral("lastName")),
                                      QStringLiteral("that driver"));
    if(newLvl < 1 || newLvl > 5)
    {
        setStatusMessage(QStringLiteral("Experience must be from 1 to 5. 5 is the most experienced."));
        return false;
    }

    if(!m_queryHandler.updateDriverExperience(driverId, newLvl))
    {
        setStatusMessage(QStringLiteral("Could not update experience for %1").arg(driverName));
        return false;
    }
    refresh();
    setStatusMessage(QStringLiteral("%1 is now experience %2 of 5").arg(driverName).arg(newLvl));
    return true;
}

void PersonnelController::filterDriversByLastName(const QString& lastName)
{
    if(lastName.trimmed().isEmpty())
    {
        setDrivers(m_queryHandler.getAllDrivers());
        setStatusMessage(QStringLiteral("Showing all drivers"));
        return;
    }
    setDrivers(m_queryHandler.getDriverByLastName(lastName.trimmed().toStdString()));
    setStatusMessage(QStringLiteral("Last name %1: %2").arg(lastName.trimmed()).arg(m_drivers.size()));
}

void PersonnelController::filterDriversByExperience(int experienceLvl)
{
    setDrivers(m_queryHandler.getDriverByExpLvl(experienceLvl));
    setStatusMessage(QStringLiteral("Experience %1: %2 drivers").arg(experienceLvl).arg(m_drivers.size()));
}

bool PersonnelController::addEngineer(const QString& firstName, const QString& lastName, const QString& division)
{
    if(firstName.trimmed().isEmpty() || lastName.trimmed().isEmpty() || division.trimmed().isEmpty())
    {
        setStatusMessage(QStringLiteral("First name, last name and division required"));
        return false;
    }

    const int newId = m_queryHandler.addEngineer(
        firstName.trimmed().toStdString(),
        lastName.trimmed().toStdString(),
        division.trimmed().toStdString());

    if(newId < 0)
    {
        setStatusMessage(QStringLiteral("Failed to add engineer"));
        return false;
    }
    refresh();
    setStatusMessage(QStringLiteral("Added engineer %1 %2, %3")
                         .arg(firstName.trimmed(), lastName.trimmed(), division.trimmed()));
    return true;
}

bool PersonnelController::removeEngineer(int engineerId)
{
    const QString engineerName = nameOr(
        nameForId(m_engineers, engineerId, QStringLiteral("firstName"))
            + QStringLiteral(" ")
            + nameForId(m_engineers, engineerId, QStringLiteral("lastName")),
        QStringLiteral("that engineer"));
    if(!m_queryHandler.deleteEngineer(engineerId))
    {
        setStatusMessage(QStringLiteral("Could not delete %1").arg(engineerName));
        return false;
    }
    refresh();
    setStatusMessage(QStringLiteral("Deleted %1").arg(engineerName));
    return true;
}

void PersonnelController::filterEngineersByLastName(const QString& lastName)
{
    if(lastName.trimmed().isEmpty())
    {
        setEngineers(m_queryHandler.getAllEngineers());
        setStatusMessage(QStringLiteral("Showing all engineers"));
        return;
    }
    setEngineers(m_queryHandler.getEngineerByLastName(lastName.trimmed().toStdString()));
    setStatusMessage(QStringLiteral("Last name %1: %2").arg(lastName.trimmed()).arg(m_engineers.size()));
}

void PersonnelController::filterEngineersByDivision(const QString& division)
{
    if(division.trimmed().isEmpty())
    {
        setEngineers(m_queryHandler.getAllEngineers());
        setStatusMessage(QStringLiteral("Showing all engineers"));
        return;
    }
    setEngineers(m_queryHandler.getEngineerByDivision(division.trimmed().toStdString()));
    setStatusMessage(QStringLiteral("Division %1: %2").arg(division.trimmed()).arg(m_engineers.size()));
}

void PersonnelController::setStatusMessage(const QString& message)
{
    if(m_statusMessage == message)
    {
        return;
    }
    m_statusMessage = message;
    emit statusMessageChanged();
}

void PersonnelController::setDrivers(const std::vector<Driver>& drivers)
{
    m_drivers.clear();
    m_drivers.reserve(static_cast<int>(drivers.size()));

    for(const Driver& driver : drivers)
    {
        m_drivers.append(QVariantMap{
            {QStringLiteral("id"), driver.id},
            {QStringLiteral("firstName"), QString::fromStdString(driver.firstName)},
            {QStringLiteral("lastName"), QString::fromStdString(driver.lastName)},
            {QStringLiteral("experienceLvl"), driver.experienceLvl},
        });
    }
    emit driversChanged();
}

void PersonnelController::setEngineers(const std::vector<Engineer>& engineers)
{
    m_engineers.clear();
    m_engineers.reserve(static_cast<int>(engineers.size()));

    for(const Engineer& engineer : engineers)
    {
        m_engineers.append(QVariantMap{
            {QStringLiteral("id"), engineer.id},
            {QStringLiteral("firstName"), QString::fromStdString(engineer.firstName)},
            {QStringLiteral("lastName"), QString::fromStdString(engineer.lastName)},
            {QStringLiteral("division"), QString::fromStdString(engineer.division)},
        });
    }
    emit engineersChanged();
}
