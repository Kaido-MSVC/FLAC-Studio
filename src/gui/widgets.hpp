#pragma once

#include <QLabel>
#include <QProgressBar>
#include <QSpinBox>
#include <QVBoxLayout>

namespace widgets {

inline QVBoxLayout* layout(QWidget* page)
{
    auto* result = new QVBoxLayout(page);
    result->setContentsMargins(18, 16, 18, 16);
    result->setSpacing(12);
    return result;
}

inline QLabel* label(const QString& text, int headingSize = 0)
{
    auto* result = new QLabel(text);
    result->setTextFormat(Qt::PlainText);
    result->setWordWrap(true);
    if (headingSize) {
        auto font = result->font();
        font.setPointSize(headingSize);
        font.setWeight(QFont::DemiBold);
        result->setFont(font);
    }
    return result;
}

inline QSpinBox* spin(int min, int max, int initial, const QString& name)
{
    auto* result = new QSpinBox;
    result->setRange(min, max);
    result->setValue(initial);
    result->setAccessibleName(name);
    return result;
}

inline QProgressBar* progress(const QString& name)
{
    auto* result = new QProgressBar;
    result->setAccessibleName(name);
    result->setRange(0, 100);
    result->setValue(0);
    return result;
}

} // namespace widgets
