#pragma once

#include <array>
#include <chrono>
#include <lvgl/src/lv_core/lv_obj.h>
#include "components/datetime/DateTimeController.h"
#include "displayapp/Controllers.h"
#include "displayapp/screens/Screen.h"
#include "displayapp/widgets/StatusIcons.h"
#include "utility/DirtyValue.h"

namespace Pinetime {
  namespace Controllers {
    class AlarmController;
    class Battery;
    class Ble;
    class NotificationManager;
  }

  namespace Applications {
    namespace Screens {

      class WatchFaceRfc3339 : public Screen {
      public:
        WatchFaceRfc3339(Controllers::DateTime& dateTimeController,
                         const Controllers::Battery& batteryController,
                         const Controllers::Ble& bleController,
                         const Controllers::AlarmController& alarmController,
                         Controllers::NotificationManager& notificationManager);
        ~WatchFaceRfc3339() override;

        void Refresh() override;

      private:
        Utility::DirtyValue<std::chrono::sys_time<std::chrono::minutes>> localMinute {};
        Utility::DirtyValue<bool> notificationState {};
        Utility::DirtyValue<std::chrono::sys_time<std::chrono::minutes>> utcMinute {};

        lv_obj_t* labelDate;
        std::array<lv_obj_t*, 3> labelTimes;
        lv_obj_t* labelWeeks;
        lv_obj_t* notificationIcon;

        Controllers::DateTime& dateTimeController;
        Controllers::NotificationManager& notificationManager;

        lv_task_t* taskRefresh;
        Widgets::StatusIcons statusIcons;
      };
    }

    template <>
    struct WatchFaceTraits<WatchFace::Rfc3339> {
      static constexpr WatchFace watchFace = WatchFace::Rfc3339;
      static constexpr const char* name = "RFC 3339";

      static Screens::Screen* Create(AppControllers& controllers) {
        return new Screens::WatchFaceRfc3339(controllers.dateTimeController,
                                             controllers.batteryController,
                                             controllers.bleController,
                                             controllers.alarmController,
                                             controllers.notificationManager);
      };

      static bool IsAvailable(Pinetime::Controllers::FS& /*filesystem*/) {
        return true;
      }
    };
  }
}
