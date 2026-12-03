#include "SessionController.hpp"
#include "QObjectControllers/NameLookup.hpp"

SessionController::SessionController(QueryHandler& queryHandler, QObject* parent)
    : QObject(parent)
    , m_queryHandler(queryHandler)
{
    refresh();
}

QVariantList SessionController::tracks() const
{
    return m_tracks;
}

QVariantList SessionController::sessions() const
{
    return m_sessions;
}

QVariantMap SessionController::selectedSessionDetails() const
{
    return m_selectedSessionDetails;
}

QString SessionController::statusMessage() const
{
    return m_statusMessage;
}

void SessionController::refresh()
{
    setTracks(m_queryHandler.getAllTracks());
    setSessions(m_queryHandler.getAllSessions());
    setSelectedSessionDetails({});
}

bool SessionController::addTrack(const QString& name, const QString& location)
{
    if(name.trimmed().isEmpty())
    {
        setStatusMessage(QStringLiteral("Track name required"));
        return false;
    }

    if(location.trimmed().isEmpty())
    {
        setStatusMessage(QStringLiteral("Location required"));
        return false;
    }

    const int newId = m_queryHandler.addTrack(
        name.trimmed().toStdString(),
        location.trimmed().toStdString());

    if(newId < 0)
    {
        setStatusMessage(QStringLiteral("Failed to add track"));
        return false;
    }
    refresh();
    setStatusMessage(QStringLiteral("Added track %1").arg(name.trimmed()));
    return true;
}

bool SessionController::removeTrack(int trackId)
{
    const QString trackName = nameOr(nameForId(m_tracks, trackId), QStringLiteral("that track"));
    if(!m_queryHandler.deleteTrack(trackId))
    {
        setStatusMessage(QStringLiteral("Cannot delete %1 — delete its sessions first").arg(trackName));
        return false;
    }
    refresh();
    setStatusMessage(QStringLiteral("Deleted %1").arg(trackName));
    return true;
}

bool SessionController::startSession(int trackId, const QString& sessionType, const QString& weather)
{
    if(trackId <= 0)
    {
        setStatusMessage(QStringLiteral("Select a track first"));
        return false;
    }

    if(sessionType.trimmed().isEmpty())
    {
        setStatusMessage(QStringLiteral("Session type required"));
        return false;
    }

    if(weather.trimmed().isEmpty())
    {
        setStatusMessage(QStringLiteral("Weather required"));
        return false;
    }

    const int newId = m_queryHandler.startSession(
        trackId,
        sessionType.trimmed().toStdString(),
        weather.trimmed().toStdString());

    if(newId < 0)
    {
        setStatusMessage(QStringLiteral("Failed to start session"));
        return false;
    }
    refresh();
    const QString trackName = nameOr(nameForId(m_tracks, trackId), QStringLiteral("the selected track"));
    setStatusMessage(QStringLiteral("Started %1 · %2 on %3")
                         .arg(sessionType.trimmed(), weather.trimmed(), trackName));
    return true;
}

bool SessionController::removeSession(int sessionId)
{
    QString kind;
    for(const QVariant& row : m_sessions)
    {
        const QVariantMap map = row.toMap();
        if(map.value(QStringLiteral("id")).toInt() == sessionId)
        {
            kind = map.value(QStringLiteral("sessionType")).toString()
                   + QStringLiteral(" · ")
                   + map.value(QStringLiteral("weather")).toString();
            break;
        }
    }
    kind = nameOr(kind, QStringLiteral("that session"));

    if(!m_queryHandler.deleteSession(sessionId))
    {
        setStatusMessage(QStringLiteral("Could not delete %1").arg(kind));
        return false;
    }
    refresh();
    setStatusMessage(QStringLiteral("Deleted %1 and its runs").arg(kind));
    return true;
}

void SessionController::loadSessionDetails(int sessionId)
{
    const SessionDetails details = m_queryHandler.getSessionDetails(sessionId);

    if(details.sessionId <= 0)
    {
        setSelectedSessionDetails({});
        setStatusMessage(QStringLiteral("Could not load that session"));
        return;
    }

    setSelectedSessionDetails(QVariantMap{
        {QStringLiteral("sessionId"), details.sessionId},
        {QStringLiteral("sessionDate"), QString::fromStdString(details.sessionDate)},
        {QStringLiteral("trackId"), details.trackId},
        {QStringLiteral("trackName"), QString::fromStdString(details.trackName)},
        {QStringLiteral("trackLocation"), QString::fromStdString(details.trackLocation)},
        {QStringLiteral("sessionType"), QString::fromStdString(details.sessionType)},
        {QStringLiteral("weather"), QString::fromStdString(details.weather)},
    });
    setStatusMessage(QStringLiteral("%1 · %2 · %3")
                         .arg(QString::fromStdString(details.trackName),
                              QString::fromStdString(details.sessionType),
                              QString::fromStdString(details.weather)));
}

void SessionController::setStatusMessage(const QString& message)
{
    if(m_statusMessage == message)
    {
        return;
    }
    m_statusMessage = message;
    emit statusMessageChanged();
}

void SessionController::setTracks(const std::vector<Track>& tracks)
{
    m_tracks.clear();
    m_tracks.reserve(static_cast<int>(tracks.size()));

    for(const Track& track : tracks)
    {
        m_tracks.append(QVariantMap{
            {QStringLiteral("id"), track.id},
            {QStringLiteral("name"), QString::fromStdString(track.name)},
            {QStringLiteral("location"), QString::fromStdString(track.location)},
        });
    }
    emit tracksChanged();
}

void SessionController::setSessions(const std::vector<RaceSession>& sessions)
{
    m_sessions.clear();
    m_sessions.reserve(static_cast<int>(sessions.size()));

    for(const RaceSession& session : sessions)
    {
        m_sessions.append(QVariantMap{
            {QStringLiteral("id"), session.id},
            {QStringLiteral("trackId"), session.trackId},
            {QStringLiteral("sessionType"), QString::fromStdString(session.sessionType)},
            {QStringLiteral("sessionDate"), QString::fromStdString(session.sessionDate)},
            {QStringLiteral("weather"), QString::fromStdString(session.weather)},
        });
    }
    emit sessionsChanged();
}

void SessionController::setSelectedSessionDetails(const QVariantMap& details)
{
    if(m_selectedSessionDetails == details)
    {
        return;
    }
    m_selectedSessionDetails = details;
    emit selectedSessionDetailsChanged();
}
