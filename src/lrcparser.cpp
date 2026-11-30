#include "lrcparser.h"

#include <QRegularExpression>
#include <algorithm>

namespace LyricsNext {

namespace {

qint64 parseFractionMs(const QString &frac)
{
    if (frac.isEmpty()) {
        return 0;
    }
    bool ok = false;
    int val = frac.toInt(&ok);
    if (!ok) {
        return 0;
    }
    if (frac.size() == 1) {
        return val * 100;
    }
    if (frac.size() == 2) {
        return val * 10;
    }
    return frac.left(3).toInt();
}

QList<WordToken> parseInlineWords(const QString &rawBody, qint64 lineStartMs, qint64 offsetMs, QString &outCleanText)
{
    static const QRegularExpression inlineWordRe(
        QStringLiteral(R"(<(\d{1,3}):(\d{1,2})(?:[.:](\d{1,3}))?>)"));

    QList<WordToken> words;
    auto it = inlineWordRe.globalMatch(rawBody);
    if (!it.hasNext()) {
        outCleanText = rawBody.trimmed();
        return words;
    }

    int lastPos = 0;
    qint64 currentWordStart = lineStartMs;
    bool hasPending = false;
    QString clean;

    while (it.hasNext()) {
        const auto m = it.next();
        const QString segment = rawBody.mid(lastPos, m.capturedStart() - lastPos);
        if (!segment.isEmpty()) {
            if (hasPending) {
                WordToken tok;
                tok.timestampMs = currentWordStart;
                tok.text = segment;
                words.append(tok);
                clean += segment;
            } else if (!segment.trimmed().isEmpty()) {
                WordToken tok;
                tok.timestampMs = lineStartMs;
                tok.text = segment;
                words.append(tok);
                clean += segment;
            }
        }

        const qint64 mins = m.captured(1).toLongLong();
        const qint64 secs = m.captured(2).toLongLong();
        const qint64 ms = parseFractionMs(m.captured(3));
        currentWordStart = qMax<qint64>(0, mins * 60000 + secs * 1000 + ms - offsetMs);
        hasPending = true;
        lastPos = m.capturedEnd();
    }

    const QString tail = rawBody.mid(lastPos);
    if (!tail.isEmpty() && hasPending) {
        WordToken tok;
        tok.timestampMs = currentWordStart;
        tok.text = tail;
        words.append(tok);
        clean += tail;
    }

    outCleanText = clean.trimmed();
    return words;
}

void finalizeWordDurations(QList<LyricLine> &lines)
{
    for (int i = 0; i < lines.size(); ++i) {
        auto &words = lines[i].words;
        if (words.isEmpty()) {
            continue;
        }
        const qint64 lineEndMs = lines[i].timestampMs + lines[i].durationMs;
        for (int j = 0; j < words.size(); ++j) {
            if (words[j].durationMs > 0) {
                continue;
            }
            if (j + 1 < words.size()) {
                words[j].durationMs = qMax<qint64>(50, words[j + 1].timestampMs - words[j].timestampMs);
            } else {
                words[j].durationMs = qMax<qint64>(100, lineEndMs - words[j].timestampMs);
            }
        }
    }
}

} // namespace

QList<LyricLine> LrcParser::parseLines(const QString &lrcContent, bool *hasTimestamps)
{
    if (hasTimestamps) {
        *hasTimestamps = false;
    }

    QList<LyricLine> result;
    const QString normalized = QString(lrcContent).replace(QStringLiteral("\r\n"), QStringLiteral("\n"))
                                                  .replace(QLatin1Char('\r'), QLatin1Char('\n'));
    const QStringList rawLines = normalized.split(QLatin1Char('\n'));

    static const QRegularExpression timeTagRe(
        QStringLiteral(R"(\[(\d{1,3}):(\d{1,2})(?:[.:](\d{1,3}))?\])"));
    static const QRegularExpression offsetTagRe(
        QStringLiteral(R"(^\[offset:\s*([+-]?\d+)\s*\]$)"),
        QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression metaTagRe(
        QStringLiteral(R"(^\[[a-zA-Z]+:.*\]$)"));

    qint64 offsetMs = 0;
    bool foundTimestamp = false;

    for (const QString &rawLine : rawLines) {
        const QString trimmed = rawLine.trimmed();
        if (trimmed.isEmpty()) {
            continue;
        }

        const auto offsetMatch = offsetTagRe.match(trimmed);
        if (offsetMatch.hasMatch()) {
            offsetMs = offsetMatch.captured(1).toLongLong();
            continue;
        }

        QList<qint64> timestamps;
        int lastTagEnd = 0;
        auto it = timeTagRe.globalMatch(trimmed);
        while (it.hasNext()) {
            const auto m = it.next();
            const qint64 mins = m.captured(1).toLongLong();
            const qint64 secs = m.captured(2).toLongLong();
            const qint64 ms = parseFractionMs(m.captured(3));
            const qint64 totalMs = qMax<qint64>(0, mins * 60000 + secs * 1000 + ms - offsetMs);
            timestamps.append(totalMs);
            lastTagEnd = m.capturedEnd();
        }

        if (timestamps.isEmpty()) {
            if (metaTagRe.match(trimmed).hasMatch()) {
                continue;
            }
            continue;
        }

        foundTimestamp = true;
        const QString rawBody = trimmed.mid(lastTagEnd);

        for (qint64 ts : timestamps) {
            LyricLine line;
            line.timestampMs = ts;
            QString cleanText;
            QList<WordToken> words = parseInlineWords(rawBody, ts, offsetMs, cleanText);
            line.text = cleanText;
            if (timestamps.size() == 1 && !words.isEmpty()) {
                line.words = std::move(words);
            }
            result.append(std::move(line));
        }
    }

    if (foundTimestamp) {
        if (hasTimestamps) {
            *hasTimestamps = true;
        }
        std::stable_sort(result.begin(), result.end(), [](const LyricLine &a, const LyricLine &b) {
            return a.timestampMs < b.timestampMs;
        });

        QList<LyricLine> merged;
        merged.reserve(result.size());
        for (const auto &line : result) {
            if (!merged.isEmpty() && qAbs(merged.last().timestampMs - line.timestampMs) <= 20) {
                if (merged.last().text.isEmpty()) {
                    merged.last().text = line.text;
                    merged.last().words = line.words;
                } else if (!line.text.isEmpty() && merged.last().translation.isEmpty()
                           && line.text != merged.last().text) {
                    merged.last().translation = line.text;
                }
            } else {
                merged.append(line);
            }
        }
        return merged;
    }

    // Plain text fallback when no timestamps are present
    for (const QString &rawLine : rawLines) {
        const QString trimmed = rawLine.trimmed();
        if (trimmed.isEmpty() || metaTagRe.match(trimmed).hasMatch()) {
            continue;
        }
        LyricLine line;
        line.timestampMs = 0;
        line.text = trimmed;
        result.append(line);
    }

    return result;
}

void LrcParser::mergeTranslations(QList<LyricLine> &baseLines, const QList<LyricLine> &transLines)
{
    if (baseLines.isEmpty() || transLines.isEmpty()) {
        return;
    }

    int transIdx = 0;
    for (auto &base : baseLines) {
        if (base.text.isEmpty()) {
            continue;
        }
        while (transIdx < transLines.size() && transLines[transIdx].timestampMs < base.timestampMs - 250) {
            ++transIdx;
        }
        if (transIdx < transLines.size() && qAbs(transLines[transIdx].timestampMs - base.timestampMs) <= 250) {
            const QString transText = transLines[transIdx].text.trimmed();
            if (!transText.isEmpty() && transText != base.text) {
                base.translation = transText;
            }
            ++transIdx;
        }
    }
}

void LrcParser::computeLineDurations(QList<LyricLine> &lines, qint64 trackDurationMs)
{
    for (int i = 0; i < lines.size(); ++i) {
        if (lines[i].durationMs > 0) {
            continue;
        }
        if (i + 1 < lines.size()) {
            lines[i].durationMs = qMax<qint64>(0, lines[i + 1].timestampMs - lines[i].timestampMs);
        } else if (trackDurationMs > lines[i].timestampMs) {
            lines[i].durationMs = trackDurationMs - lines[i].timestampMs;
        } else {
            lines[i].durationMs = 5000;
        }
    }
}

LyricsResult LrcParser::parse(const QString &lrcContent,
                              const QString &translationContent,
                              qint64 trackDurationMs)
{
    LyricsResult result;
    if (lrcContent.trimmed().isEmpty()) {
        result.errorMessage = QStringLiteral("Empty lyrics content");
        return result;
    }

    bool hasTimestamps = false;
    QList<LyricLine> lines = parseLines(lrcContent, &hasTimestamps);
    if (lines.isEmpty()) {
        result.errorMessage = QStringLiteral("No lyric lines parsed");
        return result;
    }

    if (hasTimestamps && !translationContent.trimmed().isEmpty()) {
        bool transHasTimestamps = false;
        const QList<LyricLine> transLines = parseLines(translationContent, &transHasTimestamps);
        if (transHasTimestamps) {
            mergeTranslations(lines, transLines);
        }
    }

    if (hasTimestamps) {
        computeLineDurations(lines, trackDurationMs);
        finalizeWordDurations(lines);
        result.type = LyricsType::Synced;
    } else {
        result.type = LyricsType::Plain;
    }

    result.lines = std::move(lines);
    result.success = true;
    return result;
}

LyricsResult LrcParser::parseYrc(const QString &yrcContent,
                                 const QString &translationContent,
                                 qint64 trackDurationMs)
{
    LyricsResult result;
    if (yrcContent.trimmed().isEmpty()) {
        result.errorMessage = QStringLiteral("Empty YRC content");
        return result;
    }

    static const QRegularExpression yrcLineRe(QStringLiteral(R"(^\[(\d+),(\d+)\](.*)$)"));
    static const QRegularExpression yrcWordRe(QStringLiteral(R"(\((\d+),(\d+),\d+\)([^\(]*))"));

    const QString normalized = QString(yrcContent).replace(QStringLiteral("\r\n"), QStringLiteral("\n"))
                                                  .replace(QLatin1Char('\r'), QLatin1Char('\n'));
    const QStringList rawLines = normalized.split(QLatin1Char('\n'));

    QList<LyricLine> lines;
    for (const QString &rawLine : rawLines) {
        const QString trimmed = rawLine.trimmed();
        if (trimmed.isEmpty() || trimmed.startsWith(QLatin1Char('{'))) {
            continue;
        }

        const auto lineMatch = yrcLineRe.match(trimmed);
        if (!lineMatch.hasMatch()) {
            continue;
        }

        LyricLine line;
        line.timestampMs = lineMatch.captured(1).toLongLong();
        line.durationMs = lineMatch.captured(2).toLongLong();
        const QString body = lineMatch.captured(3);

        QString fullText;
        auto wordIt = yrcWordRe.globalMatch(body);
        while (wordIt.hasNext()) {
            const auto wm = wordIt.next();
            WordToken tok;
            tok.timestampMs = wm.captured(1).toLongLong();
            tok.durationMs = wm.captured(2).toLongLong();
            tok.text = wm.captured(3);
            if (!tok.text.isEmpty()) {
                fullText += tok.text;
                line.words.append(tok);
            }
        }

        line.text = fullText.trimmed();
        if (!line.text.isEmpty() || !line.words.isEmpty()) {
            lines.append(std::move(line));
        }
    }

    if (lines.isEmpty()) {
        result.errorMessage = QStringLiteral("No YRC lyric lines parsed");
        return result;
    }

    std::stable_sort(lines.begin(), lines.end(), [](const LyricLine &a, const LyricLine &b) {
        return a.timestampMs < b.timestampMs;
    });

    if (!translationContent.trimmed().isEmpty()) {
        bool transHasTimestamps = false;
        const QList<LyricLine> transLines = parseLines(translationContent, &transHasTimestamps);
        if (transHasTimestamps) {
            mergeTranslations(lines, transLines);
        }
    }

    computeLineDurations(lines, trackDurationMs);
    finalizeWordDurations(lines);

    result.success = true;
    result.type = LyricsType::Synced;
    result.lines = std::move(lines);
    return result;
}

} // namespace LyricsNext
