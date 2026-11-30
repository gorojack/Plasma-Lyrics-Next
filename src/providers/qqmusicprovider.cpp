#include "qqmusicprovider.h"
#include "../lrcparser.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkRequest>
#include <QUrl>
#include <QUrlQuery>

namespace LyricsNext {

namespace {

QString decodeMaybeBase64(const QString &raw)
{
    const QString trimmed = raw.trimmed();
    if (trimmed.isEmpty()) {
        return {};
    }
    if (trimmed.contains(QLatin1Char('[')) || trimmed.contains(QLatin1Char('\n'))) {
        return trimmed;
    }
    const QByteArray decoded = QByteArray::fromBase64(trimmed.toUtf8());
    const QString decodedStr = QString::fromUtf8(decoded);
    return decodedStr.contains(QLatin1Char('[')) ? decodedStr : trimmed;
}

} // namespace

QQMusicProvider::QQMusicProvider(QNetworkAccessManager *nam, QObject *parent)
    : LyricsProvider(nam, parent)
{
}

QQMusicProvider::~QQMusicProvider()
{
    for (auto *reply : std::as_const(m_activeReplies)) {
        if (reply) {
            reply->abort();
            reply->deleteLater();
        }
    }
    m_activeReplies.clear();
}

void QQMusicProvider::cancelRequest(quint64 requestId)
{
    if (auto *reply = m_activeReplies.take(requestId)) {
        reply->abort();
        reply->deleteLater();
    }
}

void QQMusicProvider::fetchLyrics(quint64 requestId, const TrackInfo &track)
{
    cancelRequest(requestId);

    const QString keyword = (normalizeTitle(track.title) + QLatin1Char(' ') + normalizeArtist(track.artist)).trimmed();
    QUrl url(QStringLiteral("https://c.y.qq.com/soso/fcgi-bin/client_search_cp"));
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("format"), QStringLiteral("json"));
    query.addQueryItem(QStringLiteral("n"), QStringLiteral("5"));
    query.addQueryItem(QStringLiteral("p"), QStringLiteral("1"));
    query.addQueryItem(QStringLiteral("w"), keyword);
    url.setQuery(query);

    QNetworkRequest req(url);
    req.setRawHeader("Referer", "https://y.qq.com/");
    req.setHeader(QNetworkRequest::UserAgentHeader,
                  QStringLiteral("Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36"));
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

        LyricsResult fail;
        fail.providerId = id();

        if (reply->error() != QNetworkReply::NoError) {
            fail.errorMessage = reply->errorString();
            Q_EMIT finished(requestId, fail);
            return;
        }

        const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        const QJsonArray list = doc.object()
                                    .value(QStringLiteral("data"))
                                    .toObject()
                                    .value(QStringLiteral("song"))
                                    .toObject()
                                    .value(QStringLiteral("list"))
                                    .toArray();
        if (list.isEmpty()) {
            fail.errorMessage = QStringLiteral("No matching song on QQ Music");
            Q_EMIT finished(requestId, fail);
            return;
        }

        QString bestMid;
        int bestScore = -1000;
        for (const auto &val : list) {
            const QJsonObject song = val.toObject();
            const QString mid = song.value(QStringLiteral("songmid")).toString();
            const QString songName = song.value(QStringLiteral("songname")).toString();
            const qint64 duration = song.value(QStringLiteral("interval")).toInteger() * 1000;
            QStringList singers;
            const QJsonArray singerArr = song.value(QStringLiteral("singer")).toArray();
            for (const auto &s : singerArr) {
                singers.append(s.toObject().value(QStringLiteral("name")).toString());
            }
            const int score = computeMatchScore(track, songName, singers.join(QStringLiteral(", ")), duration);
            if (score > bestScore && !mid.isEmpty()) {
                bestScore = score;
                bestMid = mid;
            }
        }

        if (bestMid.isEmpty()) {
            fail.errorMessage = QStringLiteral("Invalid QQ Music songmid");
            Q_EMIT finished(requestId, fail);
            return;
        }

        fetchSongLyrics(requestId, bestMid, bestScore, track);
    });
}

void QQMusicProvider::fetchSongLyrics(quint64 requestId, const QString &songMid, int matchScore, const TrackInfo &track)
{
    QUrl url(QStringLiteral("https://c.y.qq.com/lyric/fcgi-bin/fcg_query_lyric_new.fcg"));
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("songmid"), songMid);
    query.addQueryItem(QStringLiteral("format"), QStringLiteral("json"));
    query.addQueryItem(QStringLiteral("nobase64"), QStringLiteral("1"));
    url.setQuery(query);

    QNetworkRequest req(url);
    req.setRawHeader("Referer", "https://y.qq.com/");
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
        const QString mainLrc = decodeMaybeBase64(root.value(QStringLiteral("lyric")).toString());
        const QString transLrc = decodeMaybeBase64(root.value(QStringLiteral("trans")).toString());

        if (mainLrc.isEmpty()) {
            res.errorMessage = QStringLiteral("No lyrics returned from QQ Music");
            Q_EMIT finished(requestId, res);
            return;
        }

        res = LrcParser::parse(mainLrc, transLrc, track.durationMs);
        res.providerId = id();
        res.matchScore = matchScore;
        Q_EMIT finished(requestId, res);
    });
}

} // namespace LyricsNext
