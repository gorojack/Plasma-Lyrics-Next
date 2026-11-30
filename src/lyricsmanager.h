#pragma once

#include "lyricstypes.h"
#include "mpriscontroller.h"

#include <QHash>
#include <QNetworkAccessManager>
#include <QObject>
#include <QPointer>
#include <QStringList>
#include <QTimer>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

namespace LyricsNext {

class LyricsProvider;

class LyricsManager : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(LyricsNext::MprisController *mprisController READ mprisController WRITE setMprisController NOTIFY mprisControllerChanged)
    Q_PROPERTY(QStringList providerOrder READ providerOrder WRITE setProviderOrder NOTIFY providerOrderChanged)
    Q_PROPERTY(bool cacheEnabled READ cacheEnabled WRITE setCacheEnabled NOTIFY cacheEnabledChanged)
    Q_PROPERTY(qint64 offsetMs READ offsetMs WRITE setOffsetMs NOTIFY offsetMsChanged)
    Q_PROPERTY(qint64 globalOffsetMs READ globalOffsetMs WRITE setGlobalOffsetMs NOTIFY globalOffsetMsChanged)

    Q_PROPERTY(QString status READ status NOTIFY lyricsChanged)
    Q_PROPERTY(QString activeProviderId READ activeProviderId NOTIFY lyricsChanged)
    Q_PROPERTY(QString activeProviderName READ activeProviderName NOTIFY lyricsChanged)
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY lyricsChanged)
    Q_PROPERTY(bool hasSyncedLyrics READ hasSyncedLyrics NOTIFY lyricsChanged)
    Q_PROPERTY(bool hasTranslation READ hasTranslation NOTIFY lyricsChanged)
    Q_PROPERTY(QVariantList lines READ lines NOTIFY lyricsChanged)
    Q_PROPERTY(QVariantList availableProviders READ availableProviders CONSTANT)

    Q_PROPERTY(int currentLineIndex READ currentLineIndex NOTIFY currentLineChanged)
    Q_PROPERTY(QString currentLineText READ currentLineText NOTIFY currentLineChanged)
    Q_PROPERTY(QString currentTranslation READ currentTranslation NOTIFY currentLineChanged)
    Q_PROPERTY(QString nextLineText READ nextLineText NOTIFY currentLineChanged)
    Q_PROPERTY(QString nextTranslation READ nextTranslation NOTIFY currentLineChanged)
    Q_PROPERTY(qreal lineProgress READ lineProgress NOTIFY lineProgressChanged)
    Q_PROPERTY(bool hasWordLyrics READ hasWordLyrics NOTIFY currentLineChanged)
    Q_PROPERTY(QString wordPrefixText READ wordPrefixText NOTIFY lineProgressChanged)
    Q_PROPERTY(QString activeWordText READ activeWordText NOTIFY lineProgressChanged)
    Q_PROPERTY(qreal activeWordProgress READ activeWordProgress NOTIFY lineProgressChanged)

public:
    explicit LyricsManager(QObject *parent = nullptr);
    ~LyricsManager() override = default;

    MprisController *mprisController() const;
    void setMprisController(MprisController *controller);

    QStringList providerOrder() const;
    void setProviderOrder(const QStringList &order);

    bool cacheEnabled() const;
    void setCacheEnabled(bool enabled);

    qint64 offsetMs() const;
    void setOffsetMs(qint64 offset);

    qint64 globalOffsetMs() const;
    void setGlobalOffsetMs(qint64 offset);

    QString status() const;
    QString activeProviderId() const;
    QString activeProviderName() const;
    QString errorMessage() const;
    bool hasSyncedLyrics() const;
    bool hasTranslation() const;
    QVariantList lines() const;
    QVariantList availableProviders() const;

    int currentLineIndex() const;
    QString currentLineText() const;
    QString currentTranslation() const;
    QString nextLineText() const;
    QString nextTranslation() const;
    qreal lineProgress() const;
    bool hasWordLyrics() const;
    QString wordPrefixText() const;
    QString activeWordText() const;
    qreal activeWordProgress() const;

    Q_INVOKABLE void retrySearch();
    Q_INVOKABLE void searchWithProvider(const QString &providerId);
    Q_INVOKABLE void clearCache();
    Q_INVOKABLE void adjustOffset(qint64 deltaMs);
    Q_INVOKABLE void resetOffset();

Q_SIGNALS:
    void mprisControllerChanged();
    void providerOrderChanged();
    void cacheEnabledChanged();
    void offsetMsChanged();
    void globalOffsetMsChanged();
    void lyricsChanged();
    void currentLineChanged();
    void lineProgressChanged();

private Q_SLOTS:
    void onTrackInfoUpdated(const LyricsNext::TrackInfo &track);
    void onPositionTick(qint64 positionMs);
    void onDebounceTimeout();
    void onProviderFinished(quint64 requestId, const LyricsNext::LyricsResult &result);

private:
    void startSearch(bool bypassCache, const QString &forcedProviderId = QString());
    void tryNextProvider();
    void cancelAllProviders();
    void applyResult(const LyricsResult &result);
    void updatePositionState(qint64 positionMs);
    int findLineIndex(qint64 effectivePosMs) const;

    QString cacheFilePath(const TrackInfo &track) const;
    bool loadFromCache(const TrackInfo &track, LyricsResult &outResult) const;
    void saveToCache(const TrackInfo &track, const LyricsResult &result) const;

    QNetworkAccessManager m_nam;
    QHash<QString, LyricsProvider *> m_providers;
    QStringList m_providerOrder;
    bool m_cacheEnabled = true;
    qint64 m_offsetMs = 0;
    qint64 m_globalOffsetMs = 0;

    QPointer<MprisController> m_mpris;
    QTimer m_debounceTimer;

    TrackInfo m_currentTrack;
    LyricsResult m_currentResult;
    QString m_status = QStringLiteral("Idle");
    QString m_errorMessage;

    quint64 m_requestCounter = 0;
    quint64 m_activeRequestId = 0;
    QStringList m_pendingQueue;
    LyricsResult m_bestFallbackResult;
    bool m_bypassCacheForCurrent = false;

    int m_currentLineIndex = -1;
    qreal m_lineProgress = 0.0;
    QString m_wordPrefixText;
    QString m_activeWordText;
    qreal m_activeWordProgress = 0.0;
};

} // namespace LyricsNext
