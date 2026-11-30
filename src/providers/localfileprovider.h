#pragma once

#include "lyricsprovider.h"
#include "../translator.h"

namespace LyricsNext {

class LocalFileProvider : public LyricsProvider
{
    Q_OBJECT

public:
    explicit LocalFileProvider(QNetworkAccessManager *nam, QObject *parent = nullptr);

    QString id() const override { return QStringLiteral("local"); }
    QString displayName() const override {
        return Translator::systemIsChinese() ? QStringLiteral("本地 LRC 文件") : QStringLiteral("Local .lrc File");
    }

    void fetchLyrics(quint64 requestId, const TrackInfo &track) override;
    void cancelRequest(quint64 requestId) override;
};

} // namespace LyricsNext
