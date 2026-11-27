#include "text.hpp"
#include <QCoreApplication>
#include <QTranslator>
#include <memory>

using namespace Qt::StringLiterals;

namespace studio {
namespace {

const QTranslator& legacyCatalog()
{
    static const auto catalog = [] {
        auto result = std::make_unique<QTranslator>();
        // 缺少清冊時，Text::format 會使用原始訊息。
        static_cast<void>(result->load(u":/i18n/studio_zh_TW.qm"_s));
        return result;
    }();
    return *catalog;
}

} // namespace

QString Text::format(bool stable) const
{
    if (!source) {
        return plain;
    }
    auto pattern = stable ? legacyCatalog().translate(context, source, nullptr, count)
                          : QCoreApplication::translate(context, source, nullptr, count);
    if (pattern.isNull()) {
        pattern = QString::fromUtf8(source);
    }
    if (count >= 0) {
        // QCoreApplication::translate 已代入 %n；QTranslator 與原文後援則需自行代入。
        pattern.replace(u"%n"_s, QString::number(count));
    }
    if (arguments.empty()) {
        return pattern;
    }
    QString result;
    result.reserve(pattern.size());
    for (qsizetype i = 0; i < pattern.size(); ++i) {
        const auto ch = pattern.at(i);
        if (ch == u'%' && i + 1 < pattern.size()) {
            const auto next = pattern.at(i + 1).unicode();
            if (next >= u'1' && next <= u'9' && std::size_t(next - u'1') < arguments.size()) {
                result += arguments[std::size_t(next - u'1')].format(stable);
                ++i;
                continue;
            }
        }
        result += ch;
    }
    return result;
}

QString Text::display() const { return format(false); }
QString Text::legacy() const { return format(true); }

QStringList displayStrings(const Messages& messages)
{
    QStringList result;
    result.reserve(messages.size());
    for (const auto& message : messages) {
        result.append(message.display());
    }
    return result;
}

QStringList legacyStrings(const Messages& messages)
{
    QStringList result;
    result.reserve(messages.size());
    for (const auto& message : messages) {
        result.append(message.legacy());
    }
    return result;
}

} // namespace studio
