#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QMetaType>
#include <QString>

namespace LyricsNext {

enum class LyricsType {
    None = 0,
    Synced,
    Plain,
    Instrumental
};

struct TrackInfo {
    QString title;
    QString artist;
    QString album;
    QString trackUrl;
    QString artUrl;
    qint64 durationMs = 0;

    bool isValid() const {
        return !title.trimmed().isEmpty();
    }

    QString cacheKeySource() const {
        return QStringLiteral("%1|%2|%3|%4")
            .arg(title.trimmed().toLower(),
                 artist.trimmed().toLower(),
                 album.trimmed().toLower())
            .arg(durationMs / 1000);
    }

    bool operator==(const TrackInfo &other) const {
        return title == other.title
            && artist == other.artist
            && album == other.album
            && trackUrl == other.trackUrl
            && durationMs == other.durationMs;
    }

    bool operator!=(const TrackInfo &other) const {
        return !(*this == other);
    }
};

struct WordToken {
    qint64 timestampMs = 0;
    qint64 durationMs = 0;
    QString text;

    QJsonObject toJson() const {
        return QJsonObject{
            {QStringLiteral("t"), timestampMs},
            {QStringLiteral("d"), durationMs},
            {QStringLiteral("w"), text},
        };
    }

    static WordToken fromJson(const QJsonObject &obj) {
        return WordToken{
            obj.value(QStringLiteral("t")).toInteger(),
            obj.value(QStringLiteral("d")).toInteger(),
            obj.value(QStringLiteral("w")).toString(),
        };
    }
};

struct LyricLine {
    qint64 timestampMs = 0;
    qint64 durationMs = 0;
    QString text;
    QString translation;
    QList<WordToken> words;

    QJsonObject toJson() const {
        QJsonObject obj{
            {QStringLiteral("t"), timestampMs},
            {QStringLiteral("d"), durationMs},
            {QStringLiteral("text"), text},
        };
        if (!translation.isEmpty()) {
            obj.insert(QStringLiteral("trans"), translation);
        }
        if (!words.isEmpty()) {
            QJsonArray arr;
            for (const auto &w : words) {
                arr.append(w.toJson());
            }
            obj.insert(QStringLiteral("words"), arr);
        }
        return obj;
    }

    static LyricLine fromJson(const QJsonObject &obj) {
        LyricLine line;
        line.timestampMs = obj.value(QStringLiteral("t")).toInteger();
        line.durationMs = obj.value(QStringLiteral("d")).toInteger();
        line.text = obj.value(QStringLiteral("text")).toString();
        line.translation = obj.value(QStringLiteral("trans")).toString();
        const QJsonArray arr = obj.value(QStringLiteral("words")).toArray();
        line.words.reserve(arr.size());
        for (const auto &val : arr) {
            line.words.append(WordToken::fromJson(val.toObject()));
        }
        return line;
    }
};

struct LyricsResult {
    bool success = false;
    QString errorMessage;
    QString providerId;
    LyricsType type = LyricsType::None;
    QList<LyricLine> lines;
    int matchScore = 0;

    QJsonObject toJson() const {
        QJsonArray linesArr;
        for (const auto &line : lines) {
            linesArr.append(line.toJson());
        }
        return QJsonObject{
            {QStringLiteral("success"), success},
            {QStringLiteral("error"), errorMessage},
            {QStringLiteral("provider"), providerId},
            {QStringLiteral("type"), static_cast<int>(type)},
            {QStringLiteral("score"), matchScore},
            {QStringLiteral("lines"), linesArr},
        };
    }

    static LyricsResult fromJson(const QJsonObject &obj) {
        LyricsResult res;
        res.success = obj.value(QStringLiteral("success")).toBool();
        res.errorMessage = obj.value(QStringLiteral("error")).toString();
        res.providerId = obj.value(QStringLiteral("provider")).toString();
        res.type = static_cast<LyricsType>(obj.value(QStringLiteral("type")).toInt());
        res.matchScore = obj.value(QStringLiteral("score")).toInt();
        const QJsonArray arr = obj.value(QStringLiteral("lines")).toArray();
        res.lines.reserve(arr.size());
        for (const auto &val : arr) {
            res.lines.append(LyricLine::fromJson(val.toObject()));
        }
        return res;
    }
};

} // namespace LyricsNext

Q_DECLARE_METATYPE(LyricsNext::TrackInfo)
Q_DECLARE_METATYPE(LyricsNext::LyricLine)
Q_DECLARE_METATYPE(LyricsNext::LyricsResult)
