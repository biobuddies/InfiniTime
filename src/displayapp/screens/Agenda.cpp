#include "displayapp/screens/Agenda.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include "components/settings/Settings.h"
#include "displayapp/InfiniTimeTheme.h"

using namespace Pinetime::Applications::Screens;
using Pinetime::Controllers::CalendarService;
using Pinetime::Controllers::DateTime;
using Pinetime::Controllers::Settings;

namespace {
  constexpr uint8_t lineHeight = 26;
  constexpr uint8_t rowHeight = 80;

  using Text = std::array<char, 24>;

  Text FormatDay(std::chrono::sys_days day, std::chrono::sys_days today) {
    if (day == today) {
      return {"Today"};
    }
    if (day == today + std::chrono::days {1}) {
      return {"Tomorrow"};
    }
    const std::chrono::year_month_day date {day};
    Text text;
    snprintf(text.data(),
             text.size(),
             "%s %u %s",
             DateTime::DayOfWeekShortToStringLow(static_cast<DateTime::Days>(std::chrono::weekday {day}.iso_encoding())),
             static_cast<unsigned>(date.day()),
             DateTime::MonthShortToStringLow(static_cast<DateTime::Months>(static_cast<unsigned>(date.month()))));
    return text;
  }

  Text FormatTime(std::chrono::seconds sinceMidnight, Settings::ClockType clockType) {
    const std::chrono::hh_mm_ss time {sinceMidnight};
    const auto hours = static_cast<int>(time.hours().count());
    const auto minutes = static_cast<int>(time.minutes().count());
    Text text;
    if (clockType == Settings::ClockType::H12) {
      snprintf(text.data(), text.size(), "%d:%02d %s", (hours + 11) % 12 + 1, minutes, hours < 12 ? "AM" : "PM");
    } else {
      snprintf(text.data(), text.size(), "%02d:%02d", hours, minutes);
    }
    return text;
  }

  lv_obj_t* CreateLine(uint8_t row, uint8_t line, lv_color_t color) {
    lv_obj_t* label = lv_label_create(lv_scr_act(), nullptr);
    lv_label_set_long_mode(label, LV_LABEL_LONG_DOT);
    lv_obj_set_size(label, LV_HOR_RES, lineHeight);
    lv_obj_set_pos(label, 0, row * rowHeight + line * lineHeight);
    lv_obj_set_style_local_text_color(label, LV_LABEL_PART_MAIN, LV_STATE_DEFAULT, color);
    return label;
  }
}

Agenda::Agenda(CalendarService& calendarService, DateTime& dateTimeController, Settings& settingsController)
  : calendarService {calendarService}, dateTimeController {dateTimeController}, settingsController {settingsController} {
  for (uint8_t row = 0; row < rowsPerPage; row++) {
    rows[row] = {.when = CreateLine(row, 0, Colors::orange),
                 .title = CreateLine(row, 1, LV_COLOR_WHITE),
                 .location = CreateLine(row, 2, Colors::lightGray)};
  }
  Refresh();
  taskRefresh = lv_task_create(RefreshTaskCallback, 5000, LV_TASK_PRIO_MID, this);
}

Agenda::~Agenda() {
  lv_task_del(taskRefresh);
  lv_obj_clean(lv_scr_act());
}

void Agenda::Refresh() {
  if (!calendarService.Upcoming(skip)) {
    skip = 0;
  }

  const auto now = std::chrono::floor<std::chrono::seconds>(dateTimeController.CurrentDateTime());
  const auto today = std::chrono::floor<std::chrono::days>(now);
  for (uint8_t row = 0; row < rowsPerPage; row++) {
    const auto event = calendarService.Upcoming(skip + row);
    if (!event) {
      lv_label_set_text_static(rows[row].when, "");
      lv_label_set_text_static(rows[row].title, row == 0 ? "No upcoming events" : "");
      lv_label_set_text_static(rows[row].location, "");
      continue;
    }

    const bool ongoing = !event->allDay && event->start <= now;
    const auto time = ongoing ? event->end : std::max(event->start, std::chrono::sys_seconds {today});
    const auto day = std::chrono::floor<std::chrono::days>(time);
    if (event->allDay) {
      lv_label_set_text(rows[row].when, FormatDay(day, today).data());
    } else if (ongoing && day == today) {
      lv_label_set_text_fmt(rows[row].when, "Until %s", FormatTime(time - day, settingsController.GetClockType()).data());
    } else {
      lv_label_set_text_fmt(rows[row].when,
                            "%s%s %s",
                            ongoing ? "Until " : "",
                            FormatDay(day, today).data(),
                            FormatTime(time - day, settingsController.GetClockType()).data());
    }
    lv_label_set_text(rows[row].title, event->title.data());
    lv_label_set_text(rows[row].location, event->location.data());
  }
}

bool Agenda::OnTouchEvent(TouchEvents event) {
  if (event == TouchEvents::SwipeUp && calendarService.Upcoming(skip + rowsPerPage)) {
    skip += rowsPerPage;
  } else if (event == TouchEvents::SwipeDown && skip > 0) {
    skip -= rowsPerPage;
  } else {
    return false;
  }
  Refresh();
  return true;
}
