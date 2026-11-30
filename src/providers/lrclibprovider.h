#pragma once

#include "lyricsprovider.h"

#include <QHash>
#include <QNetworkReply>

namespace LyricsNext {

class LrclibProvider : public LyricsProvider
{
    Q_OBJECT

public:
    explicit LrclibProvider(QNetworkAccessManager *nam, QObject *parent = nullptr);
    ~LrclibProvider() override;

    QString id() const override { return QStringLiteral("lrclib"); }
    QString displayName() const override { return QStringLiteral("LRCLIB"); }

    void fetchLyrics(quint64 requestId, const TrackInfo &track) override;
    void cancelRequest(quint64 requestId) override;

private:
    void startSearchFallback(quint64 requestId, const TrackInfo &track);
    LyricsResult parseLrclibObject(const QJsonObject &obj, const TrackInfo &track) const;

    QHash<quint64, QNetworkReply *> m_activeReplies;
};

} // namespace LyricsNext
