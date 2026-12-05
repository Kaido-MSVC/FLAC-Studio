#pragma once

#include "audio.hpp"

namespace studio {

struct TakConversion {
    Conversion conversion;
    // 原始 TAK WAV PCM 的已核對 MD5。來源未儲存 MD5 時為空。
    QByteArray verifiedSourceMd5;
};

TakConversion convertTakToFlac(const QString& input, const QString& output,
                              const EncoderOptions& options = {}, const Control& control = {});

} // namespace studio
