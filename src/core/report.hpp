#pragma once

#include "batch.hpp"
#include <QJsonDocument>

namespace studio {

double encodeMilliseconds(const Conversion& result);
QJsonObject toJson(const AudioInfo& info);
QJsonObject toJson(const PcmReport& report);
QJsonObject toJson(const Conversion& report);
QJsonObject toJson(const BatchResult& result);
void exportJson(const QString& path, const QJsonDocument& document, const Control& control = {});

} // namespace studio
