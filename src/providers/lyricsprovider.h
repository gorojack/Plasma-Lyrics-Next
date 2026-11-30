#pragma once

#include "../lyricstypes.h"

#include <QNetworkAccessManager>
#include <QObject>
#include <QString>

namespace LyricsNext {

class LyricsProvider : public QObject
{
    Q_OBJECT

public:
    explicit LyricsProvider(QNetworkAccessManager *nam, QObject *parent = nullptr);
    ~LyricsProvider() override = default;

    virtual QString id() const = 0;
    virtual QString displayName() const = 0;

    virtual void fetchLyrics(quint64 requestId, const TrackInfo &track) = 0;
    virtual void cancelRequest(quint64 requestId) = 0;

    static QString normalizeTitle(const QString &title);
    static QString normalizeArtist(const QString &artist);
    static int computeMatchScore(const TrackInfo &query,
                                 const QString &candTitle,
                                 const QString &candArtist,
                                 qint64 candDurationMs);

Q_SIGNALS:
    void finished(quint64 requestId, const LyricsNext::LyricsResult &result);

protected:
    QNetworkAccessManager *networkManager() const { return m_nam; }

private:
    QNetworkAccessManager *m_nam = nullptr;
};

} // namespace LyricsNext
