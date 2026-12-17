#include "NovaUI3/Widgets/Inputs/DatePicker.h"
#include <algorithm>
#include <charconv>
#include <cstdio>
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/DatePicker.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

DatePickerWidget::DatePickerWidget()
    : UIElement(std::string(generated::DatePickerGen::kTagName), ElementType::Box) {
    interactive = true;
    focusable = true;
    text = Utf8ToWide(IsoDate());
}

int DatePickerWidget::DaysInMonth(int year, int month) noexcept {
    static constexpr int kDays[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    const int m = std::clamp(month, 1, 12);
    if (m == 2) {
        const bool leap = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
        return leap ? 29 : 28;
    }
    return kDays[m - 1];
}

std::string DatePickerWidget::IsoDate() const {
    char buf[32]{};
    std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d", m_date.year, m_date.month, m_date.day);
    return buf;
}

void DatePickerWidget::SetDate(CalendarDate date, bool notify) {
    date.year = std::clamp(date.year, 1900, 2999);
    date.month = std::clamp(date.month, 1, 12);
    date.day = std::clamp(date.day, 1, DaysInMonth(date.year, date.month));
    if (date == m_date) return;
    m_date = date;
    text = Utf8ToWide(IsoDate());
    MarkDirty(DirtyFlags::Paint);
    if (notify) m_onDateChanged.Broadcast(m_date);
}

bool DatePickerWidget::SetIsoDate(std::string_view iso, bool notify) {
    const std::size_t d1 = iso.find('-');
    const std::size_t d2 = (d1 == std::string_view::npos) ? std::string_view::npos : iso.find('-', d1 + 1);
    if (d1 == std::string_view::npos || d2 == std::string_view::npos) return false;
    int y = 0, m = 0, d = 0;
    auto parseInt = [](std::string_view s, int& out) {
        auto res = std::from_chars(s.data(), s.data() + s.size(), out);
        return res.ec == std::errc{} && res.ptr == s.data() + s.size();
    };
    if (!parseInt(iso.substr(0, d1), y) || !parseInt(iso.substr(d1 + 1, d2 - d1 - 1), m) || !parseInt(iso.substr(d2 + 1), d)) {
        return false;
    }
    SetDate(CalendarDate{y, m, d}, notify);
    return true;
}

void DatePickerWidget::PrevMonth() {
    CalendarDate next = m_date;
    if (--next.month < 1) { next.month = 12; --next.year; }
    SetDate(next, true);
}

void DatePickerWidget::NextMonth() {
    CalendarDate next = m_date;
    if (++next.month > 12) { next.month = 1; ++next.year; }
    SetDate(next, true);
}

bool DatePickerWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    if (name == generated::DatePickerGen::Props::kDate) {
        SetIsoDate(evalVal, false);
        return true;
    }
    return false;
}

void DatePickerWidget::PaintCustomContent(RenderCommandList& out, const StyleSheet& /*sheet*/) const {
    const Rect r = LayoutRect();
    CmdText ct{};
    ct.rect = Rect{r.x + 8.0f, r.y, std::max(1.0f, r.w - 16.0f), r.h};
    ct.text = Utf8ToWide(IsoDate());
    ct.fontFamily = resolvedStyle.fontFamily;
    ct.fontSize = resolvedStyle.fontSize;
    ct.color = resolvedStyle.color;
    ct.singleLine = true;
    out.Push(std::move(ct));
}

void DatePickerWidget::PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const {
    const Rect r = LayoutRect();
    const Color bg = sheet.ParseColorValue("var(--surface-2)").value_or(Color(34, 37, 46, 255));
    const Color border = sheet.ParseColorValue("var(--border-subtle)").value_or(Color(255, 255, 255, 32));
    out.Push(CmdRoundedRect{r, 6.0f, bg, {}, 1.0f, border, {}, {}});
    CmdText ct{};
    ct.rect = Rect{r.x + 8.0f, r.y, std::max(1.0f, r.w - 16.0f), r.h};
    ct.text = Utf8ToWide(IsoDate());
    ct.fontFamily = resolvedStyle.fontFamily;
    ct.fontSize = resolvedStyle.fontSize;
    ct.color = resolvedStyle.color;
    ct.align = TextAlign::Center;
    ct.singleLine = true;
    out.Push(std::move(ct));
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(DatePicker, ::novaui3::DatePickerWidget, "DatePicker")
