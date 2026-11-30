#include "localfileprovider.h"
#include "../lrcparser.h"

#include <QFile>
#include <QFileInfo>
#include <QUrl>

namespace LyricsNext {

LocalFileProvider::LocalFileProvider(QNetworkAccessManager *nam, QObject *parent)
    : LyricsProvider(nam, parent)
{
}

void LocalFileProvider::fetchLyrics(quint64 requestId, const TrackInfo &track)
{
    LyricsResult result;
    result.providerId = id();

    const QUrl url(track.trackUrl);
    if (!url.isLocalFile()) {
        result.errorMessage = QStringLiteral("Track is not a local file");
        Q_EMIT finished(requestId, result);
        return;
    }

    const QFileInfo fi(url.toLocalFile());
    const QString basePath = fi.path() + QLatin1Char('/') + fi.completeBaseName();
    const QString lrcPath = basePath + QStringLiteral(".lrc");

    QFile lrcFile(lrcPath);
    if (!lrcFile.exists() || !lrcFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        result.errorMessage = QStringLiteral("Local .lrc file not found");
        Q_EMIT finished(requestId, result);
        return;
    }

    const QString lrcContent = QString::fromUtf8(lrcFile.readAll());
    QString transContent;
    QFile transFile(basePath + QStringLiteral(".trans.lrc"));
    if (transFile.exists() && transFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        transContent = QString::fromUtf8(transFile.readAll());
    }

    result = LrcParser::parse(lrcContent, transContent, track.durationMs);
    result.providerId = id();
    if (result.success) {
        result.matchScore = 100;
    }
    Q_EMIT finished(requestId, result);
}

void LocalFileProvider::cancelRequest(quint64 requestId)
{
    Q_UNUSED(requestId)
}

} // namespace LyricsNext
