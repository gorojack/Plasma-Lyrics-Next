#pragma once

#include "lyricsprovider.h"
#include "../translator.h"

#include <QHash>
#include <QNetworkReply>

namespace LyricsNext {

class QQMusicProvider : public LyricsProvider
{
    Q_OBJECT

public:
    explicit QQMusicProvider(QNetworkAccessManager *nam, QObject *parent = nullptr);
    ~QQMusicProvider() override;

    QString id() const override { return QStringLiteral("qqmusic"); }
    QString displayName() const override {
        return Translator::systemIsChinese() ? QStringLiteral("QQ 音乐") : QStringLiteral("QQ Music");
    }

    void fetchLyrics(quint64 requestId, const TrackInfo &track) override;
    void cancelRequest(quint64 requestId) override;

private:
    void fetchSongLyrics(quint64 requestId, const QString &songMid, int matchScore, const TrackInfo &track);

    QHash<quint64, QNetworkReply *> m_activeReplies;
};

} // namespace LyricsNext
