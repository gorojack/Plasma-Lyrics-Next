#pragma once

#include "lyricstypes.h"
#include <QString>

namespace LyricsNext {

class LrcParser
{
public:
    static LyricsResult parse(const QString &lrcContent,
                              const QString &translationContent = QString(),
                              qint64 trackDurationMs = 0);

    static LyricsResult parseYrc(const QString &yrcContent,
                                 const QString &translationContent = QString(),
                                 qint64 trackDurationMs = 0);

    static QList<LyricLine> parseLines(const QString &lrcContent, bool *hasTimestamps = nullptr);
    static void mergeTranslations(QList<LyricLine> &baseLines, const QList<LyricLine> &transLines);
    static void computeLineDurations(QList<LyricLine> &lines, qint64 trackDurationMs = 0);
};

} // namespace LyricsNext
