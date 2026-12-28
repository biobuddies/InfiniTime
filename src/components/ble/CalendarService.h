#pragma once

#include <array>
#include <chrono>
#include <cstdint>
#include <optional>

#define min // workaround: nimble's min/max macros conflict with libstdc++
#define max
#include <host/ble_gap.h>
#include <host/ble_uuid.h>
#undef max
#undef min

#include <FreeRTOS.h>
#include <semphr.h>

#include "components/datetime/DateTimeController.h"

namespace Pinetime {
  namespace Controllers {
    class CalendarService {
    public:
      static constexpr uint8_t MaxEvents = 12;
      static constexpr uint8_t MaxTitleBytes = 40;
      static constexpr uint8_t MaxLocationBytes = 32;

      struct Event {
        std::chrono::sys_seconds start; // local time, like DateTime::CurrentDateTime()
        std::chrono::sys_seconds end;
        bool allDay;
        std::array<char, MaxTitleBytes + 1> title;
        std::array<char, MaxLocationBytes + 1> location;
      };

      explicit CalendarService(DateTime& dateTimeController);

      void Init();
      int OnCommand(struct ble_gatt_access_ctxt* ctxt);

      /** @return the event after `skip` others, among those that have not ended */
      std::optional<Event> Upcoming(uint8_t skip) const;

    private:
      DateTime& dateTimeController;
      SemaphoreHandle_t mutex = nullptr;

      std::array<Event, MaxEvents> events;
      uint8_t eventCount = 0;

      struct ble_gatt_chr_def characteristicDefinition[2];
      struct ble_gatt_svc_def serviceDefinition[2];
    };
  }
}
