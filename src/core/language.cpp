#include "language.hpp"
#include <QCoreApplication>
#include <windows.h>
#include <vector>

using namespace Qt::StringLiterals;

namespace studio {

std::optional<Language> parseLanguage(QStringView tag)
{
    if (tag == u"auto") {
        return Language::system;
    }
    if (tag == u"zh-TW") {
        return Language::chinese;
    }
    if (tag == u"ja-JP") {
        return Language::japanese;
    }
    if (tag == u"en-US") {
        return Language::english;
    }
    return std::nullopt;
}

QString languageTag(Language language)
{
    switch (language) {
    case Language::system: return u"auto"_s;
    case Language::chinese: return u"zh-TW"_s;
    case Language::japanese: return u"ja-JP"_s;
    case Language::english: return u"en-US"_s;
    }
    return u"en-US"_s;
}

Language languageForUiTag(QStringView tag)
{
    const QLocale locale(tag);
    if (locale.language() == QLocale::Chinese && locale.script() == QLocale::TraditionalHanScript) {
        return Language::chinese;
    }
    if (locale.language() == QLocale::Japanese) {
        return Language::japanese;
    }
    return Language::english;
}

Language systemUiLanguage()
{
    ULONG count = 0;
    ULONG length = 0;
    if (!GetUserPreferredUILanguages(MUI_LANGUAGE_NAME, &count, nullptr, &length) || !count || !length) {
        return Language::english;
    }
    std::vector<wchar_t> names(length);
    if (!GetUserPreferredUILanguages(MUI_LANGUAGE_NAME, &count, names.data(), &length) || !count) {
        return Language::english;
    }
    // 第一項是顯示語言。Windows 的後續項目是備援語言。
    return languageForUiTag(QString::fromWCharArray(names.data()));
}

QLocale uiLocale(Language selected)
{
    return QLocale(languageTag(selected == Language::system ? systemUiLanguage() : selected));
}

Translators::~Translators()
{
    if (application_) {
        QCoreApplication::removeTranslator(application_.get());
    }
}

bool Translators::select(Language selected)
{
    const auto requested = selected == Language::system ? systemUiLanguage() : selected;
    if (requested == active_) {
        return true;
    }
    auto next = std::make_unique<QTranslator>();
    const auto path = requested == Language::chinese ? u":/i18n/studio_zh_TW.qm"_s
                    : requested == Language::japanese ? u":/i18n/studio_ja_JP.qm"_s
                                                      : u":/i18n/studio_en_US.qm"_s;
    if (!next->load(path)) {
        // 英文是原文語言，清冊只提供單複數形式；缺少時仍可用原文顯示。
        if (requested != Language::english) {
            return false;
        }
        next.reset();
    }
    active_ = requested;
    if (next) {
        QCoreApplication::installTranslator(next.get());
    }
    if (application_) {
        QCoreApplication::removeTranslator(application_.get());
    }
    application_ = std::move(next);
    return true;
}

} // namespace studio
