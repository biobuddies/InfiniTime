#include "displayapp/screens/WatchFaceRfc3339.h"

#include <ctime>
#include <lvgl/lvgl.h>
#include "components/ble/NotificationManager.h"
#include "displayapp/InfiniTimeTheme.h"
#include "displayapp/screens/NotificationIcon.h"

using namespace Pinetime::Applications::Screens;
using namespace std::chrono_literals;

namespace {
  lv_obj_t* CreateLabel(const lv_font_t& font, lv_color_t color, lv_coord_t y) {
    lv_obj_t* label = lv_label_create(lv_scr_act(), nullptr);
    lv_obj_set_style_local_text_font(label, LV_LABEL_PART_MAIN, LV_STATE_DEFAULT, &font);
    lv_obj_set_style_local_text_color(label, LV_LABEL_PART_MAIN, LV_STATE_DEFAULT, color);
    lv_label_set_recolor(label, true);
    lv_label_set_text_static(label, "");
    lv_obj_set_auto_realign(label, true);
    lv_obj_align(label, nullptr, LV_ALIGN_CENTER, 0, y);
    return label;
  }

  struct Zone {
    const char* format;
    std::chrono::hours standardOffset;
    bool observesDaylight;
  };

  // LVGL recolors text between # marks: 0xb0b0b0 is Colors::lightGray
  constexpr std::array<Zone, 3> zones {{
    {"%H:%M #b0b0b0 Z#", 0h, false},
    {"%H:%M #b0b0b0 E#", -5h, true},
    {"%H:%M #b0b0b0 P#", -8h, true},
  }};

  // 15 U.S.C. 260a: from 2:00 standard time on the second Sunday in March
  // to 2:00 daylight time, 1:00 standard, on the first Sunday in November
  std::chrono::hours UtcOffset(const Zone& zone, std::chrono::sys_time<std::chrono::minutes> utc) {
    using namespace std::chrono;
    const auto standard = utc + zone.standardOffset;
    const year year = year_month_day {floor<days>(standard)}.year();
    const bool isDaylight = zone.observesDaylight && standard >= sys_days {year / March / Sunday[2]} + 2h &&
                            standard < sys_days {year / November / Sunday[1]} + 1h;
    return zone.standardOffset + (isDaylight ? 1h : 0h);
  }

  void SetTime(lv_obj_t* label, const char* format, std::chrono::sys_time<std::chrono::minutes> time) {
    const std::time_t timestamp = std::chrono::system_clock::to_time_t(time);
    char text[sizeof("13:05 #b0b0b0 E#")];
    std::strftime(text, sizeof(text), format, std::localtime(&timestamp));
    lv_label_set_text(label, text);
  }
}

WatchFaceRfc3339::WatchFaceRfc3339(Controllers::DateTime& dateTimeController,
                                   const Controllers::Battery& batteryController,
                                   const Controllers::Ble& bleController,
                                   const Controllers::AlarmController& alarmController,
                                   Controllers::NotificationManager& notificationManager)
  : labelDate {CreateLabel(jetbrains_mono_42, LV_COLOR_WHITE, -76)},
    labelTimes {CreateLabel(jetbrains_mono_42, LV_COLOR_WHITE, -32),
                CreateLabel(jetbrains_mono_42, LV_COLOR_WHITE, 12),
                CreateLabel(jetbrains_mono_42, LV_COLOR_WHITE, 56)},
    labelWeeks {CreateLabel(jetbrains_mono_42, Colors::lightGray, 100)},
    notificationIcon {lv_label_create(lv_scr_act(), nullptr)},
    dateTimeController {dateTimeController},
    notificationManager {notificationManager},
    statusIcons(batteryController, bleController, alarmController) {

  // Ten 25 pixel characters would overflow the 240 pixel screen
  lv_obj_set_style_local_text_letter_space(labelDate, LV_LABEL_PART_MAIN, LV_STATE_DEFAULT, -2);

  statusIcons.Create();

  lv_obj_set_style_local_text_color(notificationIcon, LV_LABEL_PART_MAIN, LV_STATE_DEFAULT, LV_COLOR_LIME);
  lv_label_set_text_static(notificationIcon, NotificationIcon::GetIcon(false));
  lv_obj_align(notificationIcon, nullptr, LV_ALIGN_IN_TOP_LEFT, 0, 0);

  taskRefresh = lv_task_create(RefreshTaskCallback, LV_DISP_DEF_REFR_PERIOD, LV_TASK_PRIO_MID, this);
  Refresh();
}

WatchFaceRfc3339::~WatchFaceRfc3339() {
  lv_task_del(taskRefresh);
  lv_obj_clean(lv_scr_act());
}

void WatchFaceRfc3339::Refresh() {
  statusIcons.Update();

  notificationState = notificationManager.AreNewNotificationsAvailable();
  if (notificationState.IsUpdated()) {
    lv_label_set_text_static(notificationIcon, NotificationIcon::GetIcon(notificationState.Get()));
  }

  localMinute = std::chrono::floor<std::chrono::minutes>(dateTimeController.CurrentDateTime());
  if (localMinute.IsUpdated()) {
    SetTime(labelDate, "%F", localMinute.Get());
    SetTime(labelWeeks, "U%U V%V", localMinute.Get());
  }

  utcMinute = std::chrono::floor<std::chrono::minutes>(dateTimeController.UTCDateTime());
  if (utcMinute.IsUpdated()) {
    for (size_t index = 0; index < zones.size(); index++) {
      SetTime(labelTimes[index], zones[index].format, utcMinute.Get() + UtcOffset(zones[index], utcMinute.Get()));
    }
  }
}
