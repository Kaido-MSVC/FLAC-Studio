#pragma once

#include <QCoreApplication>
#include <QString>
#include <QStringList>
#include <QList>
#include <concepts>
#include <type_traits>
#include <vector>

namespace studio {

// 直到顯示或序列化時才套用語言。參數中的路徑及使用者文字保持原樣。
struct Text {
    Text() = default;
    Text(QString literal) : plain(std::move(literal)) {}
    Text(const char* context, const char* source) : context(context), source(source) {}
    // 複數形式：source 以 QT_TRANSLATE_N_NOOP 標記並含 %n，依 count 選擇翻譯的單複數形式。
    Text(const char* context, const char* source, int count) : context(context), source(source), count(count) {}

    Text& arg(Text value) & { arguments.push_back(std::move(value)); return *this; }
    Text&& arg(Text value) && { arguments.push_back(std::move(value)); return std::move(*this); }
    template<std::integral T> Text&& arg(T value) && {
        using Number = std::conditional_t<std::is_signed_v<T>, qlonglong, qulonglong>;
        return std::move(*this).arg(QString::number(static_cast<Number>(value)));
    }

    QString display() const;
    QString legacy() const;
    bool isEmpty() const { return !source && plain.isEmpty(); }

private:
    QString format(bool stable) const;
    const char* context{};
    const char* source{};
    QString plain;
    int count{-1};
    std::vector<Text> arguments;
};

inline Text coreText(const char* source) { return Text("StudioCore", source); }

using Messages = QList<Text>;
QStringList displayStrings(const Messages& messages);
QStringList legacyStrings(const Messages& messages);

} // namespace studio
