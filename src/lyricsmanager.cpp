#include "lyricsmanager.h"
#include "providers/localfileprovider.h"
#include "providers/lrclibprovider.h"
#include "providers/neteaseprovider.h"
#include "providers/qqmusicprovider.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QStandardPaths>
#include <algorithm>

namespace LyricsNext {

LyricsManager::LyricsManager(QObject *parent)
    : QObject(parent)
    , m_providerOrder{
          QStringLiteral("local"),
          QStringLiteral("lrclib"),
          QStringLiteral("netease"),
          QStringLiteral("qqmusic"),
      }
{
    auto registerProvider = [this](LyricsProvider *p) {
        m_providers.insert(p->id(), p);
        connect(p, &LyricsProvider::finished, this, &LyricsManager::onProviderFinished);
    };

    registerProvider(new LocalFileProvider(&m_nam, this));
    registerProvider(new LrclibProvider(&m_nam, this));
    registerProvider(new NeteaseProvider(&m_nam, this));
    registerProvider(new QQMusicProvider(&m_nam, this));

    m_debounceTimer.setSingleShot(true);
    m_debounceTimer.setInterval(150);
    connect(&m_debounceTimer, &QTimer::timeout, this, &LyricsManager::onDebounceTimeout);
}

MprisController *LyricsManager::mprisController() const
{
    return m_mpris;
}

void LyricsManager::setMprisController(MprisController *controller)
{
    if (m_mpris == controller) {
        return;
    }
    if (m_mpris) {
        disconnect(m_mpris, nullptr, this, nullptr);
    }
    m_mpris = controller;
    if (m_mpris) {
        connect(m_mpris, &MprisController::trackInfoUpdated, this, &LyricsManager::onTrackInfoUpdated);
        connect(m_mpris, &MprisController::positionTick, this, &LyricsManager::onPositionTick);
        onTrackInfoUpdated(m_mpris->currentTrackInfo());
    }
    Q_EMIT mprisControllerChanged();
}

QStringList LyricsManager::providerOrder() const
{
    return m_providerOrder;
}

void LyricsManager::setProviderOrder(const QStringList &order)
{
    if (m_providerOrder == order) {
        return;
    }
    m_providerOrder = order;
    Q_EMIT providerOrderChanged();
}

bool LyricsManager::cacheEnabled() const
{
    return m_cacheEnabled;
}

void LyricsManager::setCacheEnabled(bool enabled)
{
    if (m_cacheEnabled == enabled) {
        return;
    }
    m_cacheEnabled = enabled;
    Q_EMIT cacheEnabledChanged();
}

qint64 LyricsManager::offsetMs() const
{
    return m_offsetMs;
}

void LyricsManager::setOffsetMs(qint64 offset)
{
    if (m_offsetMs == offset) {
        return;
    }
    m_offsetMs = offset;
    Q_EMIT offsetMsChanged();
    if (m_mpris) {
        updatePositionState(m_mpris->positionMs());
    }
}

qint64 LyricsManager::globalOffsetMs() const
{
    return m_globalOffsetMs;
}

void LyricsManager::setGlobalOffsetMs(qint64 offset)
{
    if (m_globalOffsetMs == offset) {
        return;
    }
    m_globalOffsetMs = offset;
    Q_EMIT globalOffsetMsChanged();
    if (m_mpris) {
        updatePositionState(m_mpris->positionMs());
    }
}

QString LyricsManager::status() const
{
    return m_status;
}

QString LyricsManager::activeProviderId() const
{
    return m_currentResult.providerId;
}

QString LyricsManager::activeProviderName() const
{
    if (auto *p = m_providers.value(m_currentResult.providerId)) {
        return p->displayName();
    }
    return m_currentResult.providerId;
}

QString LyricsManager::errorMessage() const
{
    return m_errorMessage;
}

bool LyricsManager::hasSyncedLyrics() const
{
    return m_currentResult.success && m_currentResult.type == LyricsType::Synced && !m_currentResult.lines.isEmpty();
}

bool LyricsManager::hasTranslation() const
{
    for (const auto &line : m_currentResult.lines) {
        if (!line.translation.isEmpty()) {
            return true;
        }
    }
    return false;
}

QVariantList LyricsManager::lines() const
{
    QVariantList list;
    list.reserve(m_currentResult.lines.size());
    for (const auto &line : m_currentResult.lines) {
        QVariantMap m;
        m.insert(QStringLiteral("timestampMs"), line.timestampMs);
        m.insert(QStringLiteral("durationMs"), line.durationMs);
        m.insert(QStringLiteral("text"), line.text);
        m.insert(QStringLiteral("translation"), line.translation);
        list.append(m);
    }
    return list;
}

QVariantList LyricsManager::availableProviders() const
{
    static const QStringList allIds = {
        QStringLiteral("local"),
        QStringLiteral("lrclib"),
        QStringLiteral("netease"),
        QStringLiteral("qqmusic"),
    };
    QVariantList list;
    for (const QString &id : allIds) {
        if (auto *p = m_providers.value(id)) {
            QVariantMap m;
            m.insert(QStringLiteral("id"), p->id());
            m.insert(QStringLiteral("name"), p->displayName());
            list.append(m);
        }
    }
    return list;
}

int LyricsManager::currentLineIndex() const
{
    return m_currentLineIndex;
}

QString LyricsManager::currentLineText() const
{
    if (m_currentLineIndex >= 0 && m_currentLineIndex < m_currentResult.lines.size()) {
        return m_currentResult.lines.at(m_currentLineIndex).text;
    }
    return {};
}

QString LyricsManager::currentTranslation() const
{
    if (m_currentLineIndex >= 0 && m_currentLineIndex < m_currentResult.lines.size()) {
        return m_currentResult.lines.at(m_currentLineIndex).translation;
    }
    return {};
}

QString LyricsManager::nextLineText() const
{
    const int nextIdx = m_currentLineIndex + 1;
    if (nextIdx >= 0 && nextIdx < m_currentResult.lines.size()) {
        return m_currentResult.lines.at(nextIdx).text;
    }
    return {};
}

QString LyricsManager::nextTranslation() const
{
    const int nextIdx = m_currentLineIndex + 1;
    if (nextIdx >= 0 && nextIdx < m_currentResult.lines.size()) {
        return m_currentResult.lines.at(nextIdx).translation;
    }
    return {};
}

qreal LyricsManager::lineProgress() const
{
    return m_lineProgress;
}

bool LyricsManager::hasWordLyrics() const
{
    if (m_currentLineIndex >= 0 && m_currentLineIndex < m_currentResult.lines.size()) {
        return !m_currentResult.lines.at(m_currentLineIndex).words.isEmpty();
    }
    return false;
}

QString LyricsManager::wordPrefixText() const
{
    return m_wordPrefixText;
}

QString LyricsManager::activeWordText() const
{
    return m_activeWordText;
}

qreal LyricsManager::activeWordProgress() const
{
    return m_activeWordProgress;
}

void LyricsManager::retrySearch()
{
    if (!m_currentTrack.isValid()) {
        return;
    }
    startSearch(true);
}

void LyricsManager::searchWithProvider(const QString &providerId)
{
    if (!m_currentTrack.isValid() || !m_providers.contains(providerId)) {
        return;
    }
    startSearch(true, providerId);
}

void LyricsManager::clearCache()
{
    const QString baseDir = QStandardPaths::writableLocation(QStandardPaths::CacheLocation)
                            + QStringLiteral("/plasma-lyrics-next");
    QDir dir(baseDir);
    if (dir.exists()) {
        dir.removeRecursively();
    }
}

void LyricsManager::adjustOffset(qint64 deltaMs)
{
    setOffsetMs(m_offsetMs + deltaMs);
}

void LyricsManager::resetOffset()
{
    setOffsetMs(0);
}

void LyricsManager::onTrackInfoUpdated(const TrackInfo &track)
{
    if (track == m_currentTrack) {
        return;
    }
    m_currentTrack = track;
    m_offsetMs = 0;
    Q_EMIT offsetMsChanged();

    cancelAllProviders();
    m_currentResult = LyricsResult{};
    m_currentLineIndex = -1;
    m_lineProgress = 0.0;
    m_wordPrefixText.clear();
    m_activeWordText.clear();
    m_activeWordProgress = 0.0;
    m_errorMessage.clear();

    if (!m_currentTrack.isValid()) {
        m_debounceTimer.stop();
        m_status = QStringLiteral("Idle");
        Q_EMIT lyricsChanged();
        Q_EMIT currentLineChanged();
        Q_EMIT lineProgressChanged();
        return;
    }

    m_status = QStringLiteral("Loading");
    Q_EMIT lyricsChanged();
    Q_EMIT currentLineChanged();
    Q_EMIT lineProgressChanged();

    m_debounceTimer.start();
}

void LyricsManager::onPositionTick(qint64 positionMs)
{
    updatePositionState(positionMs);
}

void LyricsManager::onDebounceTimeout()
{
    startSearch(false);
}

void LyricsManager::startSearch(bool bypassCache, const QString &forcedProviderId)
{
    cancelAllProviders();
    m_bestFallbackResult = LyricsResult{};
    m_bypassCacheForCurrent = bypassCache;
    m_errorMessage.clear();

    if (!m_currentTrack.isValid()) {
        m_status = QStringLiteral("Idle");
        Q_EMIT lyricsChanged();
        return;
    }

    if (!bypassCache && m_cacheEnabled && forcedProviderId.isEmpty()) {
        LyricsResult cached;
        if (loadFromCache(m_currentTrack, cached)) {
            applyResult(cached);
            return;
        }
    }

    m_pendingQueue.clear();
    if (!forcedProviderId.isEmpty()) {
        if (m_providers.contains(forcedProviderId)) {
            m_pendingQueue.append(forcedProviderId);
        }
    } else {
        for (const QString &pid : m_providerOrder) {
            if (m_providers.contains(pid)) {
                m_pendingQueue.append(pid);
            }
        }
    }

    if (m_pendingQueue.isEmpty()) {
        m_status = QStringLiteral("NotFound");
        m_errorMessage = QStringLiteral("No lyrics providers enabled");
        Q_EMIT lyricsChanged();
        return;
    }

    m_status = QStringLiteral("Loading");
    Q_EMIT lyricsChanged();
    tryNextProvider();
}

void LyricsManager::tryNextProvider()
{
    if (m_pendingQueue.isEmpty()) {
        if (m_bestFallbackResult.success) {
            if (m_cacheEnabled && !m_bypassCacheForCurrent) {
                saveToCache(m_currentTrack, m_bestFallbackResult);
            }
            applyResult(m_bestFallbackResult);
        } else {
            m_currentResult = LyricsResult{};
            m_status = QStringLiteral("NotFound");
            if (m_errorMessage.isEmpty()) {
                m_errorMessage = QStringLiteral("No lyrics found");
            }
            Q_EMIT lyricsChanged();
            Q_EMIT currentLineChanged();
        }
        return;
    }

    const QString nextId = m_pendingQueue.takeFirst();
    auto *provider = m_providers.value(nextId);
    if (!provider) {
        tryNextProvider();
        return;
    }

    m_activeRequestId = ++m_requestCounter;
    provider->fetchLyrics(m_activeRequestId, m_currentTrack);
}

void LyricsManager::onProviderFinished(quint64 requestId, const LyricsResult &result)
{
    if (requestId != m_activeRequestId) {
        return;
    }

    if (result.success) {
        if (result.type == LyricsType::Synced || result.type == LyricsType::Instrumental) {
            if (m_cacheEnabled) {
                saveToCache(m_currentTrack, result);
            }
            applyResult(result);
            return;
        }
        // Keep plain lyrics as fallback while trying remaining providers for synced lyrics
        if (!m_bestFallbackResult.success) {
            m_bestFallbackResult = result;
        }
    } else if (!result.errorMessage.isEmpty()) {
        m_errorMessage = result.errorMessage;
    }

    tryNextProvider();
}

void LyricsManager::cancelAllProviders()
{
    if (m_activeRequestId != 0) {
        for (auto *p : std::as_const(m_providers)) {
            p->cancelRequest(m_activeRequestId);
        }
        m_activeRequestId = 0;
    }
    m_pendingQueue.clear();
}

void LyricsManager::applyResult(const LyricsResult &result)
{
    m_currentResult = result;
    m_currentLineIndex = -1;
    m_lineProgress = 0.0;
    m_wordPrefixText.clear();
    m_activeWordText.clear();
    m_activeWordProgress = 0.0;
    m_errorMessage.clear();

    switch (result.type) {
    case LyricsType::Synced:
        m_status = QStringLiteral("Synced");
        break;
    case LyricsType::Plain:
        m_status = QStringLiteral("Plain");
        break;
    case LyricsType::Instrumental:
        m_status = QStringLiteral("Instrumental");
        break;
    case LyricsType::None:
        m_status = QStringLiteral("NotFound");
        break;
    }

    Q_EMIT lyricsChanged();
    if (m_mpris) {
        updatePositionState(m_mpris->positionMs());
    } else {
        Q_EMIT currentLineChanged();
        Q_EMIT lineProgressChanged();
    }
}

void LyricsManager::updatePositionState(qint64 positionMs)
{
    if (!hasSyncedLyrics()) {
        if (m_currentLineIndex != -1) {
            m_currentLineIndex = -1;
            Q_EMIT currentLineChanged();
        }
        if (m_lineProgress != 0.0 || !m_wordPrefixText.isEmpty() || !m_activeWordText.isEmpty()) {
            m_lineProgress = 0.0;
            m_wordPrefixText.clear();
            m_activeWordText.clear();
            m_activeWordProgress = 0.0;
            Q_EMIT lineProgressChanged();
        }
        return;
    }

    const qint64 effectivePos = positionMs + m_globalOffsetMs + m_offsetMs;
    const int newIdx = findLineIndex(effectivePos);
    const bool lineChanged = (newIdx != m_currentLineIndex);
    m_currentLineIndex = newIdx;

    qreal newProgress = 0.0;
    QString newPrefix;
    QString newActiveWord;
    qreal newActiveProgress = 0.0;

    if (newIdx >= 0 && newIdx < m_currentResult.lines.size()) {
        const auto &line = m_currentResult.lines.at(newIdx);
        if (line.durationMs > 0) {
            newProgress = qBound<qreal>(0.0,
                                        static_cast<qreal>(effectivePos - line.timestampMs)
                                            / static_cast<qreal>(line.durationMs),
                                        1.0);
        } else {
            newProgress = 1.0;
        }

        if (!line.words.isEmpty()) {
            for (const auto &w : line.words) {
                const qint64 wordEnd = w.timestampMs + w.durationMs;
                if (effectivePos >= wordEnd) {
                    newPrefix += w.text;
                } else if (effectivePos > w.timestampMs) {
                    newActiveWord = w.text;
                    newActiveProgress = w.durationMs > 0
                        ? qBound<qreal>(0.0,
                                        static_cast<qreal>(effectivePos - w.timestampMs)
                                            / static_cast<qreal>(w.durationMs),
                                        1.0)
                        : 1.0;
                    break;
                } else {
                    break;
                }
            }
        }
    }

    if (lineChanged) {
        Q_EMIT currentLineChanged();
    }
    const bool wordChanged = (newPrefix != m_wordPrefixText)
                             || (newActiveWord != m_activeWordText)
                             || !qFuzzyCompare(newActiveProgress, m_activeWordProgress);
    if (!qFuzzyCompare(newProgress, m_lineProgress) || wordChanged) {
        m_lineProgress = newProgress;
        m_wordPrefixText = newPrefix;
        m_activeWordText = newActiveWord;
        m_activeWordProgress = newActiveProgress;
        Q_EMIT lineProgressChanged();
    }
}

int LyricsManager::findLineIndex(qint64 effectivePosMs) const
{
    const auto &lines = m_currentResult.lines;
    if (lines.isEmpty() || effectivePosMs < lines.first().timestampMs) {
        return -1;
    }

    auto it = std::upper_bound(lines.cbegin(), lines.cend(), effectivePosMs,
                               [](qint64 pos, const LyricLine &line) {
                                   return pos < line.timestampMs;
                               });
    return static_cast<int>(std::distance(lines.cbegin(), it)) - 1;
}

QString LyricsManager::cacheFilePath(const TrackInfo &track) const
{
    const QByteArray hash = QCryptographicHash::hash(track.cacheKeySource().toUtf8(),
                                                   QCryptographicHash::Sha1).toHex();
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::CacheLocation)
                        + QStringLiteral("/plasma-lyrics-next");
    return dir + QLatin1Char('/') + QString::fromLatin1(hash) + QStringLiteral(".json");
}

bool LyricsManager::loadFromCache(const TrackInfo &track, LyricsResult &outResult) const
{
    QFile file(cacheFilePath(track));
    if (!file.exists() || !file.open(QIODevice::ReadOnly)) {
        return false;
    }
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    if (!doc.isObject()) {
        return false;
    }
    outResult = LyricsResult::fromJson(doc.object());
    return outResult.success;
}

void LyricsManager::saveToCache(const TrackInfo &track, const LyricsResult &result) const
{
    if (!result.success) {
        return;
    }
    const QString path = cacheFilePath(track);
    QDir().mkpath(QFileInfo(path).path());
    QFile file(path);
    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        file.write(QJsonDocument(result.toJson()).toJson(QJsonDocument::Compact));
    }
}

} // namespace LyricsNext
