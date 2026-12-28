#pragma once

#include <array>
#include <cstdint>
#include <lvgl/lvgl.h>
#include "components/ble/CalendarService.h"
#include "displayapp/Controllers.h"
#include "displayapp/apps/Apps.h"
#include "displayapp/screens/Screen.h"
#include "displayapp/screens/Symbols.h"

namespace Pinetime {
  namespace Controllers {
    class Settings;
  }

  namespace Applications {
    namespace Screens {
      class Agenda : public Screen {
      public:
        Agenda(Controllers::CalendarService& calendarService,
               Controllers::DateTime& dateTimeController,
               Controllers::Settings& settingsController);
        ~Agenda() override;

        void Refresh() override;
        bool OnTouchEvent(TouchEvents event) override;

      private:
        Controllers::CalendarService& calendarService;
        Controllers::DateTime& dateTimeController;
        Controllers::Settings& settingsController;

        static constexpr uint8_t rowsPerPage = 3;

        struct Row {
          lv_obj_t* when;
          lv_obj_t* title;
          lv_obj_t* location;
        };

        std::array<Row, rowsPerPage> rows;
        uint8_t skip = 0;
        lv_task_t* taskRefresh;
      };
    }

    template <>
    struct AppTraits<Apps::Agenda> {
      static constexpr Apps app = Apps::Agenda;
      static constexpr const char* icon = Screens::Symbols::calendar;

      static Screens::Screen* Create(AppControllers& controllers) {
        return new Screens::Agenda(*controllers.calendarService, controllers.dateTimeController, controllers.settingsController);
      };

      static bool IsAvailable(Pinetime::Controllers::FS& /*filesystem*/) {
        return true;
      };
    };
  }
}
