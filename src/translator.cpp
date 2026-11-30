#include "translator.h"

namespace LyricsNext {

Translator::Translator(QObject *parent)
    : QObject(parent)
{
}

bool Translator::systemIsChinese()
{
    return QLocale::system().name().startsWith(QLatin1String("zh"), Qt::CaseInsensitive);
}

QString Translator::languageMode() const
{
    return m_languageMode;
}

void Translator::setLanguageMode(const QString &mode)
{
    if (m_languageMode == mode) {
        return;
    }
    m_languageMode = mode;
    Q_EMIT languageChanged();
}

bool Translator::isChinese() const
{
    if (m_languageMode == QLatin1String("zh")) {
        return true;
    }
    if (m_languageMode == QLatin1String("en")) {
        return false;
    }
    return systemIsChinese();
}

QString Translator::t(const QString &zh, const QString &en) const
{
    return isChinese() ? zh : en;
}

} // namespace LyricsNext
