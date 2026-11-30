#include "neteaseprovider.h"
#include "../lrcparser.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkRequest>
#include <QUrl>
#include <QUrlQuery>

namespace LyricsNext {

NeteaseProvider::NeteaseProvider(QNetworkAccessManager *nam, QObject *parent)
    : LyricsProvider(nam, parent)
{
}

NeteaseProvider::~NeteaseProvider()
{
    for (auto *reply : std::as_const(m_activeReplies)) {
        if (reply) {
            reply->abort();
            reply->deleteLater();
        }
    }
    m_activeReplies.clear();
}

void NeteaseProvider::cancelRequest(quint64 requestId)
{
    if (auto *reply = m_activeReplies.take(requestId)) {
        reply->abort();
        reply->deleteLater();
    }
}

void NeteaseProvider::fetchLyrics(quint64 requestId, const TrackInfo &track)
{
    cancelRequest(requestId);

    const QString keyword = (normalizeTitle(track.title) + QLatin1Char(' ') + normalizeArtist(track.artist)).trimmed();
    QUrlQuery postData;
    postData.addQueryItem(QStringLiteral("s"), keyword);
    postData.addQueryItem(QStringLiteral("type"), QStringLiteral("1"));
    postData.addQueryItem(QStringLiteral("offset"), QStringLiteral("0"));
    postData.addQueryItem(QStringLiteral("total"), QStringLiteral("true"));
    postData.addQueryItem(QStringLiteral("limit"), QStringLiteral("5"));

    QNetworkRequest req(QUrl(QStringLiteral("https://music.163.com/api/search/get/web")));
    req.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/x-www-form-urlencoded"));
    req.setRawHeader("Referer", "https://music.163.com/");
    req.setHeader(QNetworkRequest::UserAgentHeader,
                  QStringLiteral("Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36"));
    req.setTransferTimeout(8000);

    QNetworkReply *reply = networkManager()->post(req, postData.toString(QUrl::FullyEncoded).toUtf8());
    m_activeReplies.insert(requestId, reply);

    connect(reply, &QNetworkReply::finished, this, [this, requestId, track, reply]() {
        if (m_activeReplies.value(requestId) == reply) {
            m_activeReplies.remove(requestId);
        }
        reply->deleteLater();

        if (reply->error() == QNetworkReply::OperationCanceledError) {
            return;
        }

        LyricsResult fail;
        fail.providerId = id();

        if (reply->error() != QNetworkReply::NoError) {
            fail.errorMessage = reply->errorString();
            Q_EMIT finished(requestId, fail);
            return;
        }

        const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        const QJsonArray songs = doc.object()
                                     .value(QStringLiteral("result"))
                                     .toObject()
                                     .value(QStringLiteral("songs"))
                                     .toArray();
        if (songs.isEmpty()) {
            fail.errorMessage = QStringLiteral("No matching song on NetEase");
            Q_EMIT finished(requestId, fail);
            return;
        }

        qint64 bestId = 0;
        int bestScore = -1000;
        for (const auto &val : songs) {
            const QJsonObject song = val.toObject();
            const qint64 songId = song.value(QStringLiteral("id")).toInteger();
            const QString songName = song.value(QStringLiteral("name")).toString();
            const qint64 duration = song.value(QStringLiteral("duration")).toInteger();
            QStringList artistNames;
            const QJsonArray artists = song.value(QStringLiteral("artists")).toArray();
            for (const auto &a : artists) {
                artistNames.append(a.toObject().value(QStringLiteral("name")).toString());
            }
            const int score = computeMatchScore(track, songName, artistNames.join(QStringLiteral(", ")), duration);
            if (score > bestScore && songId > 0) {
                bestScore = score;
                bestId = songId;
            }
        }

        if (bestId <= 0) {
            fail.errorMessage = QStringLiteral("Invalid NetEase song id");
            Q_EMIT finished(requestId, fail);
            return;
        }

        fetchSongLyrics(requestId, bestId, bestScore, track);
    });
}

void NeteaseProvider::fetchSongLyrics(quint64 requestId, qint64 songId, int matchScore, const TrackInfo &track)
{
    QUrl url(QStringLiteral("https://music.163.com/api/song/lyric"));
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("id"), QString::number(songId));
    query.addQueryItem(QStringLiteral("lv"), QStringLiteral("1"));
    query.addQueryItem(QStringLiteral("tv"), QStringLiteral("1"));
    query.addQueryItem(QStringLiteral("yv"), QStringLiteral("1"));
    url.setQuery(query);

    QNetworkRequest req(url);
    req.setRawHeader("Referer", "https://music.163.com/");
    req.setHeader(QNetworkRequest::UserAgentHeader,
                  QStringLiteral("Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36"));
    req.setTransferTimeout(8000);

    QNetworkReply *reply = networkManager()->get(req);
    m_activeReplies.insert(requestId, reply);

    connect(reply, &QNetworkReply::finished, this, [this, requestId, matchScore, track, reply]() {
        if (m_activeReplies.value(requestId) == reply) {
            m_activeReplies.remove(requestId);
        }
        reply->deleteLater();

        if (reply->error() == QNetworkReply::OperationCanceledError) {
            return;
        }

        LyricsResult res;
        res.providerId = id();

        if (reply->error() != QNetworkReply::NoError) {
            res.errorMessage = reply->errorString();
            Q_EMIT finished(requestId, res);
            return;
        }

        const QJsonObject root = QJsonDocument::fromJson(reply->readAll()).object();
        const QString yrcLrc = root.value(QStringLiteral("yrc")).toObject().value(QStringLiteral("lyric")).toString();
        const QString ytlrc = root.value(QStringLiteral("ytlrc")).toObject().value(QStringLiteral("lyric")).toString();
        const QString mainLrc = root.value(QStringLiteral("lrc")).toObject().value(QStringLiteral("lyric")).toString();
        const QString transLrc = root.value(QStringLiteral("tlyric")).toObject().value(QStringLiteral("lyric")).toString();
        const QString effectiveTrans = !ytlrc.trimmed().isEmpty() ? ytlrc : transLrc;

        if (!yrcLrc.trimmed().isEmpty()) {
            res = LrcParser::parseYrc(yrcLrc, effectiveTrans, track.durationMs);
        }

        if (!res.success) {
            if (mainLrc.trimmed().isEmpty()) {
                res.providerId = id();
                res.errorMessage = QStringLiteral("No lyrics returned from NetEase");
                Q_EMIT finished(requestId, res);
                return;
            }
            res = LrcParser::parse(mainLrc, transLrc, track.durationMs);
        }

        res.providerId = id();
        res.matchScore = matchScore;
        Q_EMIT finished(requestId, res);
    });
}

} // namespace LyricsNext
