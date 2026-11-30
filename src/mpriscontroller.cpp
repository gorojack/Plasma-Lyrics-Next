#include "mpriscontroller.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusReply>

namespace LyricsNext {

namespace {

constexpr auto MprisPrefix = "org.mpris.MediaPlayer2.";
constexpr auto MprisPath = "/org/mpris/MediaPlayer2";
constexpr auto MprisRootIface = "org.mpris.MediaPlayer2";
constexpr auto MprisPlayerIface = "org.mpris.MediaPlayer2.Player";
constexpr auto DbusPropsIface = "org.freedesktop.DBus.Properties";

QVariantMap extractVariantMap(const QVariant &var)
{
    if (var.typeId() == QMetaType::QVariantMap) {
        return var.toMap();
    }
    if (var.canConvert<QDBusArgument>()) {
        return qdbus_cast<QVariantMap>(var.value<QDBusArgument>());
    }
    return {};
}

QString extractArtist(const QVariant &var)
{
    if (var.typeId() == QMetaType::QStringList) {
        return var.toStringList().join(QStringLiteral(", "));
    }
    if (var.typeId() == QMetaType::QString) {
        return var.toString();
    }
    if (var.canConvert<QDBusArgument>()) {
        return qdbus_cast<QStringList>(var.value<QDBusArgument>()).join(QStringLiteral(", "));
    }
    return {};
}

} // namespace

MprisController::MprisController(QObject *parent)
    : QObject(parent)
{
    m_positionTimer.setInterval(25);
    connect(&m_positionTimer, &QTimer::timeout, this, &MprisController::onPositionTimerTimeout);

    m_calibrationTimer.setInterval(4000);
    connect(&m_calibrationTimer, &QTimer::timeout, this, &MprisController::onCalibrationTimerTimeout);

    auto bus = QDBusConnection::sessionBus();
    bus.connect(QStringLiteral("org.freedesktop.DBus"),
                QStringLiteral("/org/freedesktop/DBus"),
                QStringLiteral("org.freedesktop.DBus"),
                QStringLiteral("NameOwnerChanged"),
                this,
                SLOT(onNameOwnerChanged(QString,QString,QString)));

    refreshPlayers();
}

bool MprisController::hasPlayer() const
{
    return !m_activeService.isEmpty() && m_players.contains(m_activeService);
}

QString MprisController::activePlayerService() const
{
    return m_activeService;
}

QString MprisController::playerName() const
{
    if (!hasPlayer()) {
        return {};
    }
    const auto &state = m_players.value(m_activeService);
    return state.identity.isEmpty() ? m_activeService.mid(qstrlen(MprisPrefix)) : state.identity;
}

QString MprisController::playbackStatus() const
{
    return hasPlayer() ? m_players.value(m_activeService).playbackStatus : QStringLiteral("Stopped");
}

bool MprisController::isPlaying() const
{
    return playbackStatus() == QStringLiteral("Playing");
}

QString MprisController::title() const
{
    return hasPlayer() ? m_players.value(m_activeService).track.title : QString();
}

QString MprisController::artist() const
{
    return hasPlayer() ? m_players.value(m_activeService).track.artist : QString();
}

QString MprisController::album() const
{
    return hasPlayer() ? m_players.value(m_activeService).track.album : QString();
}

QString MprisController::artUrl() const
{
    return hasPlayer() ? m_players.value(m_activeService).track.artUrl : QString();
}

QString MprisController::trackUrl() const
{
    return hasPlayer() ? m_players.value(m_activeService).track.trackUrl : QString();
}

qint64 MprisController::durationMs() const
{
    return hasPlayer() ? m_players.value(m_activeService).track.durationMs : 0;
}

qint64 MprisController::positionMs() const
{
    if (!hasPlayer()) {
        return 0;
    }
    if (isPlaying() && m_positionElapsed.isValid()) {
        const double rate = m_players.value(m_activeService).rate;
        const qint64 elapsed = static_cast<qint64>(m_positionElapsed.elapsed() * (rate > 0.0 ? rate : 1.0));
        const qint64 dur = durationMs();
        const qint64 pos = m_anchorPositionMs + elapsed;
        return dur > 0 ? qMin(pos, dur) : pos;
    }
    return m_anchorPositionMs;
}

QVariantList MprisController::availablePlayers() const
{
    QVariantList list;
    for (auto it = m_players.cbegin(); it != m_players.cend(); ++it) {
        if (isServiceIgnored(it.key(), it.value().identity)) {
            continue;
        }
        QVariantMap item;
        item.insert(QStringLiteral("service"), it.key());
        item.insert(QStringLiteral("identity"),
                    it.value().identity.isEmpty() ? it.key().mid(qstrlen(MprisPrefix)) : it.value().identity);
        item.insert(QStringLiteral("status"), it.value().playbackStatus);
        list.append(item);
    }
    return list;
}

QStringList MprisController::ignoredPlayers() const
{
    return m_ignoredPlayers;
}

void MprisController::setIgnoredPlayers(const QStringList &ignored)
{
    if (m_ignoredPlayers == ignored) {
        return;
    }
    m_ignoredPlayers = ignored;
    Q_EMIT ignoredPlayersChanged();
    Q_EMIT availablePlayersChanged();
    updateActivePlayer();
}

QString MprisController::preferredPlayer() const
{
    return m_preferredPlayer;
}

void MprisController::setPreferredPlayer(const QString &service)
{
    if (m_preferredPlayer == service) {
        return;
    }
    m_preferredPlayer = service;
    Q_EMIT preferredPlayerChanged();
    updateActivePlayer();
}

TrackInfo MprisController::currentTrackInfo() const
{
    return hasPlayer() ? m_players.value(m_activeService).track : TrackInfo{};
}

void MprisController::refreshPlayers()
{
    auto *iface = QDBusConnection::sessionBus().interface();
    if (!iface) {
        return;
    }
    const QDBusReply<QStringList> reply = iface->registeredServiceNames();
    if (!reply.isValid()) {
        return;
    }

    const QStringList services = reply.value();
    for (const QString &service : services) {
        if (service.startsWith(QLatin1String(MprisPrefix)) && !m_players.contains(service)) {
            addPlayer(service);
        }
    }
}

void MprisController::playPause()
{
    callPlayerMethod(QStringLiteral("PlayPause"));
}

void MprisController::next()
{
    callPlayerMethod(QStringLiteral("Next"));
}

void MprisController::previous()
{
    callPlayerMethod(QStringLiteral("Previous"));
}

void MprisController::seek(qint64 targetPositionMs)
{
    if (!hasPlayer()) {
        return;
    }
    const qint64 clampedMs = qMax<qint64>(0, targetPositionMs);
    const qint64 currentMs = positionMs();
    // Use relative Seek(offsetUs) as it is universally supported across MPRIS2 players
    const qint64 offsetUs = (clampedMs - currentMs) * 1000;
    callPlayerMethod(QStringLiteral("Seek"), {QVariant::fromValue(offsetUs)});
    resetPositionAnchor(clampedMs);
    Q_EMIT positionMsChanged();
    Q_EMIT positionTick(clampedMs);
}

void MprisController::onNameOwnerChanged(const QString &name, const QString &oldOwner, const QString &newOwner)
{
    if (!name.startsWith(QLatin1String(MprisPrefix))) {
        return;
    }
    if (!oldOwner.isEmpty()) {
        m_ownerToService.remove(oldOwner);
    }
    if (newOwner.isEmpty() && !oldOwner.isEmpty()) {
        removePlayer(name);
    } else if (!newOwner.isEmpty()) {
        m_ownerToService.insert(newOwner, name);
        if (!m_players.contains(name)) {
            addPlayer(name);
        }
    }
}

void MprisController::addPlayer(const QString &service)
{
    PlayerState state;
    state.service = service;
    m_players.insert(service, state);

    if (auto *iface = QDBusConnection::sessionBus().interface()) {
        const QDBusReply<QString> ownerReply = iface->serviceOwner(service);
        if (ownerReply.isValid() && !ownerReply.value().isEmpty()) {
            m_ownerToService.insert(ownerReply.value(), service);
        }
    }

    auto bus = QDBusConnection::sessionBus();
    bus.connect(service,
                QLatin1String(MprisPath),
                QLatin1String(DbusPropsIface),
                QStringLiteral("PropertiesChanged"),
                this,
                SLOT(onPropertiesChanged(QString,QVariantMap,QStringList)));

    bus.connect(service,
                QLatin1String(MprisPath),
                QLatin1String(MprisPlayerIface),
                QStringLiteral("Seeked"),
                this,
                SLOT(onSeeked(qint64)));

    queryPlayerInitialState(service);
}

void MprisController::removePlayer(const QString &service)
{
    if (!m_players.contains(service)) {
        return;
    }
    auto bus = QDBusConnection::sessionBus();
    bus.disconnect(service,
                   QLatin1String(MprisPath),
                   QLatin1String(DbusPropsIface),
                   QStringLiteral("PropertiesChanged"),
                   this,
                   SLOT(onPropertiesChanged(QString,QVariantMap,QStringList)));
    bus.disconnect(service,
                   QLatin1String(MprisPath),
                   QLatin1String(MprisPlayerIface),
                   QStringLiteral("Seeked"),
                   this,
                   SLOT(onSeeked(qint64)));

    m_players.remove(service);
    if (m_lastPlayingService == service) {
        m_lastPlayingService.clear();
    }
    for (auto it = m_ownerToService.begin(); it != m_ownerToService.end();) {
        if (it.value() == service) {
            it = m_ownerToService.erase(it);
        } else {
            ++it;
        }
    }
    Q_EMIT availablePlayersChanged();

    if (m_activeService == service) {
        m_activeService.clear();
        updateActivePlayer();
    }
}

void MprisController::queryPlayerInitialState(const QString &service)
{
    auto bus = QDBusConnection::sessionBus();

    // Query Identity
    QDBusMessage idMsg = QDBusMessage::createMethodCall(
        service, QLatin1String(MprisPath), QLatin1String(DbusPropsIface), QStringLiteral("Get"));
    idMsg << QLatin1String(MprisRootIface) << QStringLiteral("Identity");
    auto *idWatcher = new QDBusPendingCallWatcher(bus.asyncCall(idMsg), this);
    connect(idWatcher, &QDBusPendingCallWatcher::finished, this, [this, service, idWatcher]() {
        idWatcher->deleteLater();
        QDBusPendingReply<QVariant> reply = *idWatcher;
        if (reply.isValid() && m_players.contains(service)) {
            m_players[service].identity = reply.value().toString();
            Q_EMIT availablePlayersChanged();
            if (service == m_activeService) {
                Q_EMIT activePlayerChanged();
            }
            updateActivePlayer();
        }
    });

    // Query Player properties
    QDBusMessage propsMsg = QDBusMessage::createMethodCall(
        service, QLatin1String(MprisPath), QLatin1String(DbusPropsIface), QStringLiteral("GetAll"));
    propsMsg << QLatin1String(MprisPlayerIface);
    auto *propsWatcher = new QDBusPendingCallWatcher(bus.asyncCall(propsMsg), this);
    connect(propsWatcher, &QDBusPendingCallWatcher::finished, this, [this, service, propsWatcher]() {
        propsWatcher->deleteLater();
        QDBusPendingReply<QVariantMap> reply = *propsWatcher;
        if (!reply.isValid() || !m_players.contains(service)) {
            return;
        }
        const QVariantMap props = reply.value();
        auto &state = m_players[service];
        if (props.contains(QStringLiteral("PlaybackStatus"))) {
            state.playbackStatus = props.value(QStringLiteral("PlaybackStatus")).toString();
            if (state.playbackStatus == QStringLiteral("Playing")) {
                m_lastPlayingService = service;
            }
        }
        if (props.contains(QStringLiteral("Rate"))) {
            state.rate = props.value(QStringLiteral("Rate")).toDouble();
        }
        if (props.contains(QStringLiteral("Metadata"))) {
            applyMetadata(state, extractVariantMap(props.value(QStringLiteral("Metadata"))));
        }
        if (props.contains(QStringLiteral("Position"))) {
            state.positionMs = props.value(QStringLiteral("Position")).toLongLong() / 1000;
        }
        Q_EMIT availablePlayersChanged();
        updateActivePlayer();
        if (service == m_activeService) {
            resetPositionAnchor(state.positionMs);
            updateTimersForStatus();
            Q_EMIT playbackStatusChanged();
            Q_EMIT trackChanged();
            Q_EMIT trackInfoUpdated(state.track);
            Q_EMIT positionMsChanged();
            Q_EMIT positionTick(positionMs());
        }
    });
}

void MprisController::queryPlayerPosition(const QString &service)
{
    if (service.isEmpty() || !m_players.contains(service)) {
        return;
    }
    QElapsedTimer rttTimer;
    rttTimer.start();

    QDBusMessage msg = QDBusMessage::createMethodCall(
        service, QLatin1String(MprisPath), QLatin1String(DbusPropsIface), QStringLiteral("Get"));
    msg << QLatin1String(MprisPlayerIface) << QStringLiteral("Position");
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(msg), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, service, watcher, rttTimer]() {
        watcher->deleteLater();
        QDBusPendingReply<QVariant> reply = *watcher;
        if (!reply.isValid() || !m_players.contains(service)) {
            return;
        }
        const qint64 halfRtt = isPlaying() ? (rttTimer.elapsed() / 2) : 0;
        const qint64 posMs = reply.value().toLongLong() / 1000 + halfRtt;
        m_players[service].positionMs = posMs;
        if (service == m_activeService) {
            if (!isPlaying() || !m_positionElapsed.isValid() || qAbs(posMs - positionMs()) > 120) {
                resetPositionAnchor(posMs);
                Q_EMIT positionMsChanged();
                Q_EMIT positionTick(posMs);
            }
        }
    });
}

void MprisController::onPropertiesChanged(const QString &interfaceName,
                                          const QVariantMap &changedProperties,
                                          const QStringList &invalidatedProperties)
{
    Q_UNUSED(invalidatedProperties)
    if (interfaceName != QLatin1String(MprisPlayerIface)) {
        return;
    }

    const QString sender = message().service();
    const QString service = m_players.contains(sender) ? sender : m_ownerToService.value(sender);
    if (service.isEmpty() || !m_players.contains(service)) {
        return;
    }

    auto &state = m_players[service];
    bool statusUpdated = false;
    bool trackUpdated = false;
    bool positionUpdated = false;

    if (changedProperties.contains(QStringLiteral("PlaybackStatus"))) {
        const QString newStatus = changedProperties.value(QStringLiteral("PlaybackStatus")).toString();
        if (state.playbackStatus != newStatus) {
            state.playbackStatus = newStatus;
            if (newStatus == QStringLiteral("Playing")) {
                m_lastPlayingService = service;
            }
            statusUpdated = true;
        }
    }

    if (changedProperties.contains(QStringLiteral("Rate"))) {
        state.rate = changedProperties.value(QStringLiteral("Rate")).toDouble();
        if (service == m_activeService) {
            resetPositionAnchor(positionMs());
        }
    }

    if (changedProperties.contains(QStringLiteral("Metadata"))) {
        const TrackInfo oldTrack = state.track;
        applyMetadata(state, extractVariantMap(changedProperties.value(QStringLiteral("Metadata"))));
        if (state.track != oldTrack || state.track.artUrl != oldTrack.artUrl) {
            trackUpdated = true;
            if (state.track != oldTrack) {
                state.positionMs = 0;
                positionUpdated = true;
            }
        }
    }

    if (changedProperties.contains(QStringLiteral("Position"))) {
        state.positionMs = changedProperties.value(QStringLiteral("Position")).toLongLong() / 1000;
        positionUpdated = true;
    }

    if (statusUpdated) {
        Q_EMIT availablePlayersChanged();
        updateActivePlayer();
    }

    if (service == m_activeService) {
        if (positionUpdated) {
            resetPositionAnchor(state.positionMs);
        }
        if (statusUpdated) {
            // Re-sync position from player when playback state changes
            if (!positionUpdated) {
                if (isPlaying()) {
                    resetPositionAnchor(m_anchorPositionMs);
                } else {
                    m_anchorPositionMs = positionMs();
                }
                queryPlayerPosition(service);
            }
            updateTimersForStatus();
            Q_EMIT playbackStatusChanged();
        }
        if (trackUpdated) {
            if (!positionUpdated) {
                queryPlayerPosition(service);
            }
            Q_EMIT trackChanged();
            Q_EMIT trackInfoUpdated(state.track);
        }
        if (positionUpdated) {
            Q_EMIT positionMsChanged();
            Q_EMIT positionTick(positionMs());
        }
    }
}

void MprisController::onSeeked(qint64 positionUs)
{
    const QString sender = message().service();
    const QString service = m_players.contains(sender) ? sender : m_ownerToService.value(sender);
    if (service.isEmpty() || !m_players.contains(service)) {
        return;
    }
    const qint64 posMs = qMax<qint64>(0, positionUs / 1000);
    m_players[service].positionMs = posMs;
    if (service == m_activeService) {
        resetPositionAnchor(posMs);
        Q_EMIT positionMsChanged();
        Q_EMIT positionTick(posMs);
    }
}

void MprisController::onPositionTimerTimeout()
{
    if (!hasPlayer() || !isPlaying()) {
        return;
    }
    const qint64 pos = positionMs();
    Q_EMIT positionMsChanged();
    Q_EMIT positionTick(pos);
}

void MprisController::onCalibrationTimerTimeout()
{
    if (hasPlayer() && isPlaying()) {
        queryPlayerPosition(m_activeService);
    }
}

void MprisController::updateActivePlayer()
{
    QString candidate;

    // 1. Preferred player if valid and not ignored
    if (!m_preferredPlayer.isEmpty() && m_players.contains(m_preferredPlayer)) {
        const auto &st = m_players.value(m_preferredPlayer);
        if (!isServiceIgnored(m_preferredPlayer, st.identity)) {
            candidate = m_preferredPlayer;
        }
    }

    // 2. Most recently started Playing player
    if (candidate.isEmpty() && !m_lastPlayingService.isEmpty() && m_players.contains(m_lastPlayingService)) {
        const auto &st = m_players.value(m_lastPlayingService);
        if (!isServiceIgnored(m_lastPlayingService, st.identity)
            && st.playbackStatus == QStringLiteral("Playing")) {
            candidate = m_lastPlayingService;
        }
    }

    // 3. Any Playing player
    if (candidate.isEmpty()) {
        for (auto it = m_players.cbegin(); it != m_players.cend(); ++it) {
            if (!isServiceIgnored(it.key(), it.value().identity)
                && it.value().playbackStatus == QStringLiteral("Playing")) {
                candidate = it.key();
                break;
            }
        }
    }

    // 3. Keep current active player if still valid and not ignored
    if (candidate.isEmpty() && !m_activeService.isEmpty() && m_players.contains(m_activeService)) {
        const auto &st = m_players.value(m_activeService);
        if (!isServiceIgnored(m_activeService, st.identity)) {
            candidate = m_activeService;
        }
    }

    // 4. Any non-ignored player
    if (candidate.isEmpty()) {
        for (auto it = m_players.cbegin(); it != m_players.cend(); ++it) {
            if (!isServiceIgnored(it.key(), it.value().identity)) {
                candidate = it.key();
                break;
            }
        }
    }

    if (candidate != m_activeService) {
        const bool hadPlayer = hasPlayer();
        m_activeService = candidate;
        if (hasPlayer()) {
            const auto &st = m_players.value(m_activeService);
            resetPositionAnchor(st.positionMs);
            queryPlayerPosition(m_activeService);
        } else {
            resetPositionAnchor(0);
        }
        updateTimersForStatus();
        if (hadPlayer != hasPlayer()) {
            Q_EMIT hasPlayerChanged();
        }
        Q_EMIT activePlayerChanged();
        Q_EMIT playbackStatusChanged();
        Q_EMIT trackChanged();
        Q_EMIT trackInfoUpdated(currentTrackInfo());
        Q_EMIT positionMsChanged();
        Q_EMIT positionTick(positionMs());
    }
}

bool MprisController::isServiceIgnored(const QString &service, const QString &identity) const
{
    for (const QString &pattern : m_ignoredPlayers) {
        const QString trimmed = pattern.trimmed();
        if (trimmed.isEmpty()) {
            continue;
        }
        if (service.contains(trimmed, Qt::CaseInsensitive)
            || (!identity.isEmpty() && identity.contains(trimmed, Qt::CaseInsensitive))) {
            return true;
        }
    }
    return false;
}

void MprisController::applyMetadata(PlayerState &state, const QVariantMap &metadata)
{
    state.track.title = metadata.value(QStringLiteral("xesam:title")).toString().trimmed();
    state.track.artist = extractArtist(metadata.value(QStringLiteral("xesam:artist")));
    state.track.album = metadata.value(QStringLiteral("xesam:album")).toString().trimmed();
    state.track.artUrl = metadata.value(QStringLiteral("mpris:artUrl")).toString().trimmed();
    state.track.trackUrl = metadata.value(QStringLiteral("xesam:url")).toString().trimmed();
    state.track.durationMs = metadata.value(QStringLiteral("mpris:length")).toLongLong() / 1000;
}

void MprisController::resetPositionAnchor(qint64 posMs)
{
    m_anchorPositionMs = qMax<qint64>(0, posMs);
    if (isPlaying()) {
        m_positionElapsed.restart();
    } else {
        m_positionElapsed.invalidate();
    }
}

void MprisController::updateTimersForStatus()
{
    if (hasPlayer() && isPlaying()) {
        if (!m_positionTimer.isActive()) {
            m_positionTimer.start();
        }
        if (!m_calibrationTimer.isActive()) {
            m_calibrationTimer.start();
        }
    } else {
        m_positionTimer.stop();
        m_calibrationTimer.stop();
    }
}

void MprisController::callPlayerMethod(const QString &method, const QVariantList &args)
{
    if (!hasPlayer()) {
        return;
    }
    QDBusMessage msg = QDBusMessage::createMethodCall(
        m_activeService, QLatin1String(MprisPath), QLatin1String(MprisPlayerIface), method);
    if (!args.isEmpty()) {
        msg.setArguments(args);
    }
    QDBusConnection::sessionBus().asyncCall(msg);
}

} // namespace LyricsNext
