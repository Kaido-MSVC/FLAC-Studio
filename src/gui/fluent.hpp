#pragma once

// Windows 11 外觀輔助元件：系統圖示字型、強調色主要按鈕、拖放區與狀態色。
// 顏色一律在繪製時從目前的調色盤取得，切換淺色／深色主題或系統強調色後會自動跟上。

#include <QFontDatabase>
#include <QGuiApplication>
#include <QIcon>
#include <QIconEngine>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QPixmap>
#include <QProxyStyle>
#include <QPushButton>
#include <QStyleOptionButton>
#include <QStyleOptionTab>
#include <QWidget>
#include <algorithm>
#include <utility>

namespace fluent {

// Segoe Fluent Icons（Windows 11）與 Segoe MDL2 Assets（Windows 10）共用的字碼。
namespace glyph {
inline constexpr char32_t addFile = 0xE8A5;
inline constexpr char32_t addFolder = 0xE8F4;
inline constexpr char32_t remove = 0xE74D;
inline constexpr char32_t clear = 0xEA99;
inline constexpr char32_t play = 0xE768;
// Cancel（✕）。Stop 字形是方框，在按鈕上看起來像未勾選的勾選框。
inline constexpr char32_t stop = 0xE711;
inline constexpr char32_t retry = 0xE72C;
inline constexpr char32_t music = 0xE8D6;
inline constexpr char32_t pending = 0xE823;
inline constexpr char32_t running = 0xE895;
inline constexpr char32_t done = 0xE930;
inline constexpr char32_t failed = 0xEA39;
inline constexpr char32_t cancelled = 0xECE4;
} // namespace glyph

enum class Tone { text, muted, accent, onAccent, success, danger };

inline QColor mix(const QColor& from, const QColor& to, qreal amount)
{
    const auto blend = [amount](float a, float b) { return a + (b - a) * float(amount); };
    return QColor::fromRgbF(blend(from.redF(), to.redF()), blend(from.greenF(), to.greenF()),
        blend(from.blueF(), to.blueF()), blend(from.alphaF(), to.alphaF()));
}

inline bool isDark(const QPalette& palette)
{
    return palette.color(QPalette::Window).lightness() < 128;
}

// 強調色上的文字，與 Win11 一致：深色主題的強調色是淺色版本，一律配深色字；淺色主題配白字。
inline QColor onAccent(const QPalette& palette)
{
    return isDark(palette) ? QColor(0, 0, 0, 228) : QColor(255, 255, 255);
}

inline QColor toneColor(Tone tone, QIcon::Mode mode)
{
    const auto palette = QGuiApplication::palette();
    if (tone == Tone::onAccent) {
        auto ink = onAccent(palette);
        if (mode == QIcon::Disabled) {
            ink.setAlphaF(isDark(palette) ? 0.59f : 0.7f);
        }
        return ink;
    }
    if (mode == QIcon::Disabled) {
        return palette.color(QPalette::Disabled, QPalette::ButtonText);
    }
    const bool dark = isDark(palette);
    switch (tone) {
    case Tone::text: return palette.color(QPalette::Active, QPalette::ButtonText);
    case Tone::muted: return palette.color(QPalette::Active, QPalette::PlaceholderText);
    case Tone::accent: return palette.color(QPalette::Active, QPalette::Accent);
    case Tone::success: return dark ? QColor(0x6C, 0xCB, 0x5F) : QColor(0x0F, 0x7B, 0x0F);
    case Tone::danger: return dark ? QColor(0xFF, 0x99, 0xA4) : QColor(0xC4, 0x2B, 0x1C);
    case Tone::onAccent: break;
    }
    return palette.color(QPalette::Active, QPalette::ButtonText);
}

inline QString iconFamily()
{
    static const QString family = [] {
        for (const auto* name : {"Segoe Fluent Icons", "Segoe MDL2 Assets"}) {
            if (QFontDatabase::hasFamily(QString::fromLatin1(name))) {
                return QString::fromLatin1(name);
            }
        }
        return QString{};
    }();
    return family;
}

class GlyphEngine final : public QIconEngine {
public:
    GlyphEngine(char32_t glyph, Tone tone) : glyph_(glyph), tone_(tone) {}

    void paint(QPainter* painter, const QRect& rect, QIcon::Mode mode, QIcon::State) override
    {
        QFont font(iconFamily());
        font.setPixelSize(std::max(1, std::min(rect.width(), rect.height())));
        font.setStyleStrategy(QFont::NoFontMerging);
        painter->save();
        painter->setRenderHint(QPainter::TextAntialiasing);
        painter->setFont(font);
        painter->setPen(toneColor(tone_, mode));
        painter->drawText(rect, Qt::AlignCenter, QString::fromUcs4(&glyph_, 1));
        painter->restore();
    }

    QPixmap pixmap(const QSize& size, QIcon::Mode mode, QIcon::State state) override
    {
        return scaledPixmap(size, mode, state, 1.0);
    }

    QPixmap scaledPixmap(const QSize& size, QIcon::Mode mode, QIcon::State state, qreal scale) override
    {
        QPixmap result((QSizeF(size) * scale).toSize());
        result.setDevicePixelRatio(scale);
        result.fill(Qt::transparent);
        QPainter painter(&result);
        paint(&painter, QRect(QPoint(), size), mode, state);
        return result;
    }

    QIconEngine* clone() const override { return new GlyphEngine(glyph_, tone_); }
    QString key() const override { return QStringLiteral("fluent-glyph"); }
    bool isNull() override { return false; }

private:
    char32_t glyph_;
    Tone tone_;
};

// 系統沒有圖示字型時改用 Qt 標準圖示，不額外內嵌字型。
inline QIcon icon(char32_t glyph, Tone tone = Tone::text, const QIcon& fallback = {})
{
    return iconFamily().isEmpty() ? fallback : QIcon(new GlyphEngine(glyph, tone));
}

// 主要動作按鈕：實心強調色，停用時保留淡化的強調色以維持層級。
class AccentButton final : public QPushButton {
public:
    AccentButton()
    {
        setAttribute(Qt::WA_Hover);
        setCursor(Qt::PointingHandCursor);
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QStyleOptionButton option;
        initStyleOption(&option);
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        const auto& colors = palette();
        const auto accent = colors.color(QPalette::Active, QPalette::Accent);
        const auto window = colors.color(QPalette::Active, QPalette::Window);
        auto fill = accent;
        auto ink = onAccent(colors);
        if (!isEnabled()) {
            // 深色主題沿用 Win11 的淺色強調色配深色字；停用時強調色只稍微淡化，深色字仍清楚可讀。
            const bool dark = isDark(colors);
            fill = mix(accent, window, dark ? 0.35 : 0.5);
            ink = dark ? QColor(0, 0, 0, 150) : mix(ink, fill, 0.3);
        } else if (isDown()) {
            fill = mix(accent, window, 0.2);
            ink.setAlphaF(0.8f);
        } else if (underMouse()) {
            fill = mix(accent, window, 0.1);
        }
        const QRectF frame = QRectF(rect()).adjusted(1, 1, -1, -1);
        if (option.state.testFlag(QStyle::State_HasFocus)) {
            painter.setPen(QPen(colors.color(QPalette::Active, QPalette::WindowText), 2));
            painter.setBrush(Qt::NoBrush);
            painter.drawRoundedRect(frame, 5, 5);
            painter.setPen(Qt::NoPen);
            painter.setBrush(fill);
            painter.drawRoundedRect(frame.adjusted(2, 2, -2, -2), 3, 3);
        } else {
            painter.setPen(Qt::NoPen);
            painter.setBrush(fill);
            painter.drawRoundedRect(frame, 4, 4);
        }

        const auto metrics = fontMetrics();
        const auto caption = text();
        const auto glyph = icon().isNull() ? QSize() : iconSize();
        const int gap = glyph.isEmpty() ? 0 : 8;
        const int width = glyph.width() + gap + metrics.horizontalAdvance(caption);
        int x = (this->width() - width) / 2;
        if (!glyph.isEmpty()) {
            icon().paint(&painter, QRect(QPoint(x, (height() - glyph.height()) / 2), glyph),
                Qt::AlignCenter, isEnabled() ? QIcon::Normal : QIcon::Disabled);
            x += glyph.width() + gap;
        }
        painter.setPen(ink);
        painter.drawText(QRect(x, 0, this->width() - x, height()), Qt::AlignLeft | Qt::AlignVCenter | Qt::TextShowMnemonic,
            caption);
    }
};

// 依目前調色盤繪製的圖示，主題切換後不會殘留舊顏色。
class IconView final : public QWidget {
public:
    IconView(QIcon icon, int size) : icon_(std::move(icon)), size_(size)
    {
        setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    }
    QSize sizeHint() const override { return {size_, size_}; }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);
        icon_.paint(&painter, rect());
    }

private:
    QIcon icon_;
    int size_;
};

// 清單區域外框：空清單時顯示虛線引導框，拖曳經過時以強調色高亮。
class DropFrame final : public QWidget {
public:
    DropFrame()
    {
        setContentsMargins(3, 3, 3, 3);
    }
    void setActive(bool active)
    {
        if (active_ != active) {
            active_ = active;
            update();
        }
    }
    void setEmpty(bool empty)
    {
        if (empty_ != empty) {
            empty_ = empty;
            update();
        }
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        if (!active_ && !empty_) {
            return;
        }
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        const auto& colors = palette();
        const QRectF frame = QRectF(rect()).adjusted(1, 1, -1, -1);
        if (active_) {
            auto tint = colors.color(QPalette::Active, QPalette::Accent);
            tint.setAlphaF(isDark(colors) ? 0.16f : 0.08f);
            painter.setBrush(tint);
            painter.setPen(QPen(colors.color(QPalette::Active, QPalette::Accent), 2));
        } else {
            auto line = colors.color(QPalette::Active, QPalette::WindowText);
            line.setAlphaF(0.28f);
            QPen pen(line, 1.5, Qt::DashLine);
            pen.setDashPattern({4, 3});
            painter.setBrush(Qt::NoBrush);
            painter.setPen(pen);
        }
        painter.drawRoundedRect(frame, 6, 6);
    }

private:
    bool active_{};
    bool empty_{true};
};

// 扁平底線式分頁。只套用在分頁列本身；樣式表會干擾 Qt 在切換主題時的調色盤傳遞，所以改用代理樣式。
class FlatTabStyle final : public QProxyStyle {
public:
    explicit FlatTabStyle(const QString& base) : QProxyStyle(base) {}

    void drawControl(ControlElement element, const QStyleOption* option, QPainter* painter,
        const QWidget* widget) const override
    {
        const auto* tab = qstyleoption_cast<const QStyleOptionTab*>(option);
        if (element == CE_TabBarTabShape && tab) {
            const auto& colors = option->palette;
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing);
            painter->setPen(Qt::NoPen);
            const QRectF area = QRectF(option->rect).adjusted(2, 3, -2, -4);
            if (option->state.testFlag(State_MouseOver) && !option->state.testFlag(State_Selected)) {
                auto hover = colors.color(QPalette::Active, QPalette::WindowText);
                hover.setAlphaF(isDark(colors) ? 0.08f : 0.05f);
                painter->setBrush(hover);
                painter->drawRoundedRect(area, 4, 4);
            }
            if (option->state.testFlag(State_Selected)) {
                const qreal width = std::max<qreal>(16, option->rect.width() - 24);
                painter->setBrush(colors.color(QPalette::Active, QPalette::Accent));
                painter->drawRoundedRect(QRectF(option->rect.center().x() + 1 - width / 2, option->rect.bottom() - 2.0,
                    width, 3), 1.5, 1.5);
            }
            painter->restore();
            return;
        }
        if (element == CE_TabBarTabLabel && tab && option->state.testFlag(State_Enabled)) {
            // 基底樣式對選取中與一般分頁使用不同色彩角色，這裡統一指定：選取中為全色，其餘略淡。
            QStyleOptionTab label = *tab;
            auto ink = label.palette.color(QPalette::Active, QPalette::WindowText);
            if (!option->state.testFlag(State_Selected)) {
                ink.setAlphaF(0.72f);
            }
            for (const auto role : {QPalette::WindowText, QPalette::ButtonText, QPalette::Text,
                                    QPalette::HighlightedText, QPalette::BrightText}) {
                label.palette.setColor(QPalette::Active, role, ink);
                label.palette.setColor(QPalette::Inactive, role, ink);
            }
            QProxyStyle::drawControl(element, &label, painter, widget);
            return;
        }
        QProxyStyle::drawControl(element, option, painter, widget);
    }

    void drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter,
        const QWidget* widget) const override
    {
        if (element == PE_FrameTabBarBase) {
            auto line = option->palette.color(QPalette::Active, QPalette::WindowText);
            line.setAlphaF(0.14f);
            painter->fillRect(QRect(option->rect.left(), option->rect.bottom(), option->rect.width(), 1), line);
            return;
        }
        QProxyStyle::drawPrimitive(element, option, painter, widget);
    }

    QSize sizeFromContents(ContentsType type, const QStyleOption* option, const QSize& size,
        const QWidget* widget) const override
    {
        auto result = QProxyStyle::sizeFromContents(type, option, size, widget);
        if (type == CT_TabBarTab) {
            result += QSize(8, 6);
        }
        return result;
    }
};

} // namespace fluent
