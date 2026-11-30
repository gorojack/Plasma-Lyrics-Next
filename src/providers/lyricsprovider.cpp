#include "lyricsprovider.h"

#include <QRegularExpression>

namespace LyricsNext {

LyricsProvider::LyricsProvider(QNetworkAccessManager *nam, QObject *parent)
    : QObject(parent)
    , m_nam(nam)
{
}

QString LyricsProvider::normalizeTitle(const QString &title)
{
    QString cleaned = title.trimmed();
    static const QRegularExpression suffixRe(
        QStringLiteral(R"(\s*[\(\[](?:live|remaster(?:ed)?|feat\.?[^\)\]]*|ft\.?[^\)\]]*|explicit|deluxe|bonus track|radio edit|instrumental)[\)\]]\s*)"),
        QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression dashRemasterRe(
        QStringLiteral(R"(\s+-\s+(?:remaster(?:ed)?|live|radio edit|single version).*$)"),
        QRegularExpression::CaseInsensitiveOption);

    cleaned.remove(suffixRe);
    cleaned.remove(dashRemasterRe);
    return cleaned.simplified();
}

QString LyricsProvider::normalizeArtist(const QString &artist)
{
    QString cleaned = artist.trimmed();
    static const QRegularExpression featRe(
        QStringLiteral(R"(\s*(?:feat\.?|ft\.?|&|,|/)\s+.*$)"),
        QRegularExpression::CaseInsensitiveOption);
    cleaned.remove(featRe);
    return cleaned.simplified();
}

int LyricsProvider::computeMatchScore(const TrackInfo &query,
                                      const QString &candTitle,
                                      const QString &candArtist,
                                      qint64 candDurationMs)
{
    int score = 0;
    const QString qTitle = normalizeTitle(query.title).toLower();
    const QString cTitle = normalizeTitle(candTitle).toLower();
    if (!qTitle.isEmpty() && qTitle == cTitle) {
        score += 50;
    } else if (!qTitle.isEmpty() && (cTitle.contains(qTitle) || qTitle.contains(cTitle))) {
        score += 25;
    }

    const QString qArtist = normalizeArtist(query.artist).toLower();
    const QString cArtist = normalizeArtist(candArtist).toLower();
    if (!qArtist.isEmpty() && !cArtist.isEmpty()) {
        if (qArtist == cArtist) {
            score += 30;
        } else if (cArtist.contains(qArtist) || qArtist.contains(cArtist)) {
            score += 15;
        }
    }

    if (query.durationMs > 0 && candDurationMs > 0) {
        const qint64 diffMs = qAbs(query.durationMs - candDurationMs);
        if (diffMs <= 2000) {
            score += 20;
        } else if (diffMs <= 5000) {
            score += 10;
        } else if (diffMs > 15000) {
            score -= 30;
        }
    }

    return score;
}

} // namespace LyricsNext
