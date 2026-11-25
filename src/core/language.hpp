#pragma once

#include <QLocale>
#include <QTranslator>
#include <memory>
#include <optional>

namespace studio {

enum class Language { system, chinese, japanese, english };

std::optional<Language> parseLanguage(QStringView tag);
QString languageTag(Language language);
Language languageForUiTag(QStringView tag);
Language systemUiLanguage();
QLocale uiLocale(Language selected);

class Translators {
public:
    ~Translators();
    bool select(Language selected);
    Language current() const { return active_; }

private:
    Language active_ = Language::english;
    std::unique_ptr<QTranslator> application_;
};

} // namespace studio
