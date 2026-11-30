#pragma once

#include "lyricsprovider.h"
#include "../translator.h"

#include <QHash>
#include <QNetworkReply>

namespace LyricsNext {

class NeteaseProvider : public LyricsProvider
{
    Q_OBJECT

public:
    explicit NeteaseProvider(QNetworkAccessManager *nam, QObject *parent = nullptr);
    ~NeteaseProvider() override;

    QString id() const override { return QStringLiteral("netease"); }
    QString displayName() const override {
        return Translator::systemIsChinese() ? QStringLiteral("网易云音乐") : QStringLiteral("NetEase Cloud Music");
    }

    void fetchLyrics(quint64 requestId, const TrackInfo &track) override;
    void cancelRequest(quint64 requestId) override;

private:
    void fetchSongLyrics(quint64 requestId, qint64 songId, int matchScore, const TrackInfo &track);

    QHash<quint64, QNetworkReply *> m_activeReplies;
};

} // namespace LyricsNext
