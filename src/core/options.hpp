#pragma once

#include "audio.hpp"
#include <QJsonObject>
#include <span>

namespace studio {

enum class SettingType { number, boolean, text };

struct EncoderSetting {
    const char* key;
    const char* title;
    const char* help;
    SettingType type;
    int min{};
    int max{};
};

std::span<const EncoderSetting> encoderSettings();
EncoderOptions parseOptions(const QJsonObject& settings);
EncoderOptions loadProfile(const QString& path);
void saveProfile(const QString& path, const EncoderOptions& options, const Control& control = {});
QJsonObject maximumCompression();

} // namespace studio
