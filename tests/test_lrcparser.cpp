#include <QtTest>

#include "lrcparser.h"
#include "providers/lyricsprovider.h"

using namespace LyricsNext;

class TestLrcParser : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void testBasicSyncedLrc()
    {
        const QString lrc = QStringLiteral(
            "[ti:Test Song]\n"
            "[ar:Test Artist]\n"
            "[00:01.50]First line\n"
            "[00:05.000]Second line\n"
            "[00:10.00]Third line\n");

        const LyricsResult res = LrcParser::parse(lrc, QString(), 15000);
        QVERIFY(res.success);
        QCOMPARE(res.type, LyricsType::Synced);
        QCOMPARE(res.lines.size(), 3);
        QCOMPARE(res.lines[0].timestampMs, 1500);
        QCOMPARE(res.lines[0].durationMs, 3500);
        QCOMPARE(res.lines[0].text, QStringLiteral("First line"));
        QCOMPARE(res.lines[1].timestampMs, 5000);
        QCOMPARE(res.lines[2].timestampMs, 10000);
        QCOMPARE(res.lines[2].durationMs, 5000);
    }

    void testMultiTimestampAndOffset()
    {
        const QString lrc = QStringLiteral(
            "[offset:500]\n"
            "[00:02.00][00:20.00]Chorus line\n"
            "[00:10.00]Verse line\n");

        const LyricsResult res = LrcParser::parse(lrc);
        QVERIFY(res.success);
        QCOMPARE(res.lines.size(), 3);
        QCOMPARE(res.lines[0].timestampMs, 1500);
        QCOMPARE(res.lines[0].text, QStringLiteral("Chorus line"));
        QCOMPARE(res.lines[1].timestampMs, 9500);
        QCOMPARE(res.lines[1].text, QStringLiteral("Verse line"));
        QCOMPARE(res.lines[2].timestampMs, 19500);
        QCOMPARE(res.lines[2].text, QStringLiteral("Chorus line"));
    }

    void testMergeSeparateTranslations()
    {
        const QString mainLrc = QStringLiteral(
            "[00:01.00]Hello world\n"
            "[00:05.00]Goodbye\n");
        const QString transLrc = QStringLiteral(
            "[00:01.05]你好世界\n"
            "[00:05.00]再见\n");

        const LyricsResult res = LrcParser::parse(mainLrc, transLrc);
        QVERIFY(res.success);
        QCOMPARE(res.lines.size(), 2);
        QCOMPARE(res.lines[0].text, QStringLiteral("Hello world"));
        QCOMPARE(res.lines[0].translation, QStringLiteral("你好世界"));
        QCOMPARE(res.lines[1].translation, QStringLiteral("再见"));
    }

    void testPlainLyricsFallback()
    {
        const QString plain = QStringLiteral("Line one\nLine two\n");
        const LyricsResult res = LrcParser::parse(plain);
        QVERIFY(res.success);
        QCOMPARE(res.type, LyricsType::Plain);
        QCOMPARE(res.lines.size(), 2);
        QCOMPARE(res.lines[0].text, QStringLiteral("Line one"));
    }

    void testNormalizationAndScore()
    {
        QCOMPARE(LyricsProvider::normalizeTitle(QStringLiteral("Song Name (Remastered)")),
                 QStringLiteral("Song Name"));
        QCOMPARE(LyricsProvider::normalizeArtist(QStringLiteral("Artist A feat. Artist B")),
                 QStringLiteral("Artist A"));

        TrackInfo q;
        q.title = QStringLiteral("Song Name (Live)");
        q.artist = QStringLiteral("Artist A");
        q.durationMs = 200000;
        const int score = LyricsProvider::computeMatchScore(
            q, QStringLiteral("Song Name"), QStringLiteral("Artist A"), 201000);
        QVERIFY(score >= 90);
    }

    void testEnhancedLrcWordTokens()
    {
        const QString lrc = QStringLiteral(
            "[00:01.00]<00:01.00>Hel<00:01.40>lo <00:01.80>world\n"
            "[00:03.00]Next\n");

        const LyricsResult res = LrcParser::parse(lrc);
        QVERIFY(res.success);
        QCOMPARE(res.lines.size(), 2);
        QCOMPARE(res.lines[0].text, QStringLiteral("Hello world"));
        QCOMPARE(res.lines[0].words.size(), 3);
        QCOMPARE(res.lines[0].words[0].timestampMs, 1000);
        QCOMPARE(res.lines[0].words[0].durationMs, 400);
        QCOMPARE(res.lines[0].words[0].text, QStringLiteral("Hel"));
        QCOMPARE(res.lines[0].words[1].timestampMs, 1400);
        QCOMPARE(res.lines[0].words[1].text, QStringLiteral("lo "));
        QCOMPARE(res.lines[0].words[2].timestampMs, 1800);
        QCOMPARE(res.lines[0].words[2].durationMs, 1200);
    }

    void testNeteaseYrcParsing()
    {
        const QString yrc = QStringLiteral(
            "{\"t\":0,\"c\":[{\"tx\":\"作词: 测试\"}]}\n"
            "[1000,2000](1000,500,0)你(1500,500,0)好(2000,1000,0)世界\n"
            "[4000,1500](4000,700,0)再(4700,800,0)见\n");
        const QString trans = QStringLiteral(
            "[00:01.00]Hello world\n"
            "[00:04.00]Goodbye\n");

        const LyricsResult res = LrcParser::parseYrc(yrc, trans, 6000);
        QVERIFY(res.success);
        QCOMPARE(res.type, LyricsType::Synced);
        QCOMPARE(res.lines.size(), 2);
        QCOMPARE(res.lines[0].text, QStringLiteral("你好世界"));
        QCOMPARE(res.lines[0].translation, QStringLiteral("Hello world"));
        QCOMPARE(res.lines[0].words.size(), 3);
        QCOMPARE(res.lines[0].words[1].timestampMs, 1500);
        QCOMPARE(res.lines[0].words[1].durationMs, 500);
        QCOMPARE(res.lines[0].words[1].text, QStringLiteral("好"));
        QCOMPARE(res.lines[1].translation, QStringLiteral("Goodbye"));
    }
};

QTEST_MAIN(TestLrcParser)
#include "test_lrcparser.moc"
