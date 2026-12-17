#pragma once

#include <string>
#include <string_view>
#include "NovaUI3/Delegate.h"
#include "NovaUI3/Element.h"

namespace novaui3 {

struct CalendarDate {
    int year{2026};
    int month{1};
    int day{1};
    bool operator==(const CalendarDate&) const noexcept = default;
};

class DatePickerWidget : public UIElement {
public:
    DatePickerWidget();

    static int DaysInMonth(int year, int month) noexcept;

    [[nodiscard]] CalendarDate Date() const noexcept { return m_date; }
    [[nodiscard]] std::string IsoDate() const;

    void SetDate(CalendarDate date, bool notify = true);
    bool SetIsoDate(std::string_view iso, bool notify = true);
    void PrevMonth();
    void NextMonth();

    Delegate<CalendarDate>& OnDateChanged() noexcept { return m_onDateChanged; }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;
    void PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const override;
    void PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const override;

private:
    CalendarDate m_date{2026, 1, 1};
    Delegate<CalendarDate> m_onDateChanged;
};

} // namespace novaui3
