#include "lrclibprovider.h"
#include "../lrcparser.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkRequest>
#include <QUrl>
#include <QUrlQuery>

namespace LyricsNext {

namespace {
constexpr auto UserAgent = "Plasma-Lyrics-Next/0.1.1";
} // namespace

LrclibProvider::LrclibProvider(QNetworkAccessManager *nam, QObject *parent)
    : LyricsProvider(nam, parent)
{
}

LrclibProvider::~LrclibProvider()
{
    for (auto *reply : std::as_const(m_activeReplies)) {
        if (reply) {
            reply->abort();
            reply->deleteLater();
        }
    }
    m_activeReplies.clear();
}

void LrclibProvider::cancelRequest(quint64 requestId)
{
    if (auto *reply = m_activeReplies.take(requestId)) {
        reply->abort();
        reply->deleteLater();
    }
}

void LrclibProvider::fetchLyrics(quint64 requestId, const TrackInfo &track)
{
    cancelRequest(requestId);

    QUrl url(QStringLiteral("https://lrclib.net/api/get"));
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("track_name"), normalizeTitle(track.title));
    if (!track.artist.isEmpty()) {
        query.addQueryItem(QStringLiteral("artist_name"), normalizeArtist(track.artist));
    }
    if (!track.album.isEmpty()) {
        query.addQueryItem(QStringLiteral("album_name"), track.album);
    }
    if (track.durationMs > 0) {
        query.addQueryItem(QStringLiteral("duration"), QString::number(qRound(track.durationMs / 1000.0)));
    }
    url.setQuery(query);

    QNetworkRequest req(url);
    req.setHeader(QNetworkRequest::UserAgentHeader, QLatin1String(UserAgent));
    req.setTransferTimeout(8000);

    QNetworkReply *reply = networkManager()->get(req);
    m_activeReplies.insert(requestId, reply);

    connect(reply, &QNetworkReply::finished, this, [this, requestId, track, reply]() {
        if (m_activeReplies.value(requestId) == reply) {
            m_activeReplies.remove(requestId);
        }
        reply->deleteLater();

        if (reply->error() == QNetworkReply::OperationCanceledError) {
            return;
        }

        if (reply->error() == QNetworkReply::NoError) {
            const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
            if (doc.isObject()) {
                const LyricsResult res = parseLrclibObject(doc.object(), track);
                if (res.success && res.type == LyricsType::Synced) {
                    Q_EMIT finished(requestId, res);
                    return;
                }
            }
        }

        // Fallback to /api/search if /api/get did not yield synced lyrics
        startSearchFallback(requestId, track);
    });
}

void LrclibProvider::startSearchFallback(quint64 requestId, const TrackInfo &track)
{
    QUrl url(QStringLiteral("https://lrclib.net/api/search"));
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("track_name"), normalizeTitle(track.title));
    if (!track.artist.isEmpty()) {
        query.addQueryItem(QStringLiteral("artist_name"), normalizeArtist(track.artist));
    }
    url.setQuery(query);

    QNetworkRequest req(url);
    req.setHeader(QNetworkRequest::UserAgentHeader, QLatin1String(UserAgent));
    req.setTransferTimeout(8000);

    QNetworkReply *reply = networkManager()->get(req);
    m_activeReplies.insert(requestId, reply);

    connect(reply, &QNetworkReply::finished, this, [this, requestId, track, reply]() {
        if (m_activeReplies.value(requestId) == reply) {
            m_activeReplies.remove(requestId);
        }
        reply->deleteLater();

        if (reply->error() == QNetworkReply::OperationCanceledError) {
            return;
        }

        LyricsResult best;
        best.providerId = id();

        if (reply->error() != QNetworkReply::NoError) {
            best.errorMessage = reply->errorString();
            Q_EMIT finished(requestId, best);
            return;
        }

        const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        if (!doc.isArray()) {
            best.errorMessage = QStringLiteral("Invalid LRCLIB search response");
            Q_EMIT finished(requestId, best);
            return;
        }

        const QJsonArray arr = doc.array();
        int bestScore = -1000;
        for (const auto &val : arr) {
            if (!val.isObject()) {
                continue;
            }
            const LyricsResult cand = parseLrclibObject(val.toObject(), track);
            if (!cand.success) {
                continue;
            }
            int score = cand.matchScore + (cand.type == LyricsType::Synced ? 40 : 0);
            if (score > bestScore) {
                bestScore = score;
                best = cand;
            }
        }

        if (!best.success && best.errorMessage.isEmpty()) {
            best.errorMessage = QStringLiteral("No lyrics found on LRCLIB");
        }
        Q_EMIT finished(requestId, best);
    });
}

LyricsResult LrclibProvider::parseLrclibObject(const QJsonObject &obj, const TrackInfo &track) const
{
    LyricsResult res;
    res.providerId = id();

    const bool instrumental = obj.value(QStringLiteral("instrumental")).toBool();
    if (instrumental) {
        res.success = true;
        res.type = LyricsType::Instrumental;
        res.matchScore = computeMatchScore(
            track,
            obj.value(QStringLiteral("trackName")).toString(),
            obj.value(QStringLiteral("artistName")).toString(),
            static_cast<qint64>(obj.value(QStringLiteral("duration")).toDouble() * 1000));
        return res;
    }

    const QString synced = obj.value(QStringLiteral("syncedLyrics")).toString();
    const QString plain = obj.value(QStringLiteral("plainLyrics")).toString();

    if (!synced.trimmed().isEmpty()) {
        res = LrcParser::parse(synced, QString(), track.durationMs);
    } else if (!plain.trimmed().isEmpty()) {
        res = LrcParser::parse(plain, QString(), track.durationMs);
    } else {
        res.errorMessage = QStringLiteral("Empty lyrics in LRCLIB response");
        return res;
    }

    res.providerId = id();
    res.matchScore = computeMatchScore(
        track,
        obj.value(QStringLiteral("trackName")).toString(),
        obj.value(QStringLiteral("artistName")).toString(),
        static_cast<qint64>(obj.value(QStringLiteral("duration")).toDouble() * 1000));
    return res;
}

} // namespace LyricsNext
