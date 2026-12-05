#pragma once

#include "io.hpp"

namespace studio::detail {

inline constexpr QByteArrayView channelTag("WAVEFORMATEXTENSIBLE_CHANNEL_MASK");
bool validTagKey(QStringView key);
void addTag(Tags& tags, QStringView key, QStringView value);
void addNumberTag(Tags& tags, QStringView key, QStringView value);
void imageDimensions(Picture& image);
void readId3(QByteArrayView bytes, Tags& tags, const Control& control);
QByteArray writeId3(const Tags& tags, Messages& warnings, const Control& control);

} // namespace studio::detail
