#pragma once

#include "lyricstypes.h"

#include <QDBusContext>
#include <QDBusObjectPath>
#include <QElapsedTimer>
#include <QHash>
#include <QObject>
#include <QStringList>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

namespace LyricsNext {

class MprisController : public QObject, protected QDBusContext
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(bool hasPlayer READ hasPlayer NOTIFY hasPlayerChanged)
    Q_PROPERTY(QString activePlayerService READ activePlayerService NOTIFY activePlayerChanged)
    Q_PROPERTY(QString playerName READ playerName NOTIFY activePlayerChanged)
    Q_PROPERTY(QString playbackStatus READ playbackStatus NOTIFY playbackStatusChanged)
    Q_PROPERTY(bool isPlaying READ isPlaying NOTIFY playbackStatusChanged)
    Q_PROPERTY(QString title READ title NOTIFY trackChanged)
    Q_PROPERTY(QString artist READ artist NOTIFY trackChanged)
    Q_PROPERTY(QString album READ album NOTIFY trackChanged)
    Q_PROPERTY(QString artUrl READ artUrl NOTIFY trackChanged)
    Q_PROPERTY(QString trackUrl READ trackUrl NOTIFY trackChanged)
    Q_PROPERTY(qint64 durationMs READ durationMs NOTIFY trackChanged)
    Q_PROPERTY(qint64 positionMs READ positionMs NOTIFY positionMsChanged)
    Q_PROPERTY(QVariantList availablePlayers READ availablePlayers NOTIFY availablePlayersChanged)
    Q_PROPERTY(QStringList ignoredPlayers READ ignoredPlayers WRITE setIgnoredPlayers NOTIFY ignoredPlayersChanged)
    Q_PROPERTY(QString preferredPlayer READ preferredPlayer WRITE setPreferredPlayer NOTIFY preferredPlayerChanged)

public:
    explicit MprisController(QObject *parent = nullptr);
    ~MprisController() override = default;

    bool hasPlayer() const;
    QString activePlayerService() const;
    QString playerName() const;
    QString playbackStatus() const;
    bool isPlaying() const;
    QString title() const;
    QString artist() const;
    QString album() const;
    QString artUrl() const;
    QString trackUrl() const;
    qint64 durationMs() const;
    qint64 positionMs() const;
    QVariantList availablePlayers() const;

    QStringList ignoredPlayers() const;
    void setIgnoredPlayers(const QStringList &ignored);

    QString preferredPlayer() const;
    Q_INVOKABLE void setPreferredPlayer(const QString &service);

    TrackInfo currentTrackInfo() const;

    Q_INVOKABLE void playPause();
    Q_INVOKABLE void next();
    Q_INVOKABLE void previous();
    Q_INVOKABLE void seek(qint64 targetPositionMs);
    Q_INVOKABLE void refreshPlayers();

Q_SIGNALS:
    void hasPlayerChanged();
    void activePlayerChanged();
    void playbackStatusChanged();
    void trackChanged();
    void positionMsChanged();
    void availablePlayersChanged();
    void ignoredPlayersChanged();
    void preferredPlayerChanged();
    void trackInfoUpdated(const LyricsNext::TrackInfo &track);
    void positionTick(qint64 positionMs);

private Q_SLOTS:
    void onNameOwnerChanged(const QString &name, const QString &oldOwner, const QString &newOwner);
    void onPropertiesChanged(const QString &interfaceName,
                             const QVariantMap &changedProperties,
                             const QStringList &invalidatedProperties);
    void onSeeked(qint64 positionUs);
    void onPositionTimerTimeout();
    void onCalibrationTimerTimeout();

private:
    struct PlayerState {
        QString service;
        QString identity;
        QString playbackStatus = QStringLiteral("Stopped");
        double rate = 1.0;
        TrackInfo track;
        qint64 positionMs = 0;
    };

    void addPlayer(const QString &service);
    void removePlayer(const QString &service);
    void queryPlayerInitialState(const QString &service);
    void queryPlayerPosition(const QString &service);
    void updateActivePlayer();
    bool isServiceIgnored(const QString &service, const QString &identity) const;
    void applyMetadata(PlayerState &state, const QVariantMap &metadata);
    void resetPositionAnchor(qint64 posMs);
    void updateTimersForStatus();
    void callPlayerMethod(const QString &method, const QVariantList &args = {});

    QHash<QString, PlayerState> m_players;
    QHash<QString, QString> m_ownerToService;
    QString m_activeService;
    QString m_lastPlayingService;
    QString m_preferredPlayer;
    QStringList m_ignoredPlayers;

    qint64 m_anchorPositionMs = 0;
    QElapsedTimer m_positionElapsed;
    QTimer m_positionTimer;
    QTimer m_calibrationTimer;
};

} // namespace LyricsNext
