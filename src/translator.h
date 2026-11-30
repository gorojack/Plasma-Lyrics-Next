#pragma once

#include <QLocale>
#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

namespace LyricsNext {

class Translator : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QString languageMode READ languageMode WRITE setLanguageMode NOTIFY languageChanged)
    Q_PROPERTY(bool isChinese READ isChinese NOTIFY languageChanged)

public:
    explicit Translator(QObject *parent = nullptr);

    static bool systemIsChinese();

    QString languageMode() const;
    void setLanguageMode(const QString &mode);

    bool isChinese() const;

    Q_INVOKABLE QString t(const QString &zh, const QString &en) const;

Q_SIGNALS:
    void languageChanged();

private:
    QString m_languageMode = QStringLiteral("system");
};

} // namespace LyricsNext
