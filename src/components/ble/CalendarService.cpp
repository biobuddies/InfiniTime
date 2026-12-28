#include "components/ble/CalendarService.h"

#include <algorithm>
#include <cstring>

using namespace Pinetime::Controllers;

namespace {
  // 0006yyxx-78fc-48fe-8e23-433b3a1942d0
  constexpr ble_uuid128_t CharUuid(uint8_t x, uint8_t y) {
    return ble_uuid128_t {.u = {.type = BLE_UUID_TYPE_128},
                          .value = {0xd0, 0x42, 0x19, 0x3a, 0x3b, 0x43, 0x23, 0x8e, 0xfe, 0x48, 0xfc, 0x78, x, y, 0x06, 0x00}};
  }

  constexpr ble_uuid128_t calendarUuid {CharUuid(0x00, 0x00)};
  constexpr ble_uuid128_t calendarDataCharUuid {CharUuid(0x01, 0x00)};

  enum class MessageType : uint8_t { Clear, Event };

  constexpr uint8_t messageHeaderBytes = 2;
  constexpr uint8_t eventHeaderBytes = 12;

  int CalendarCallback(uint16_t /*connHandle*/, uint16_t /*attrHandle*/, struct ble_gatt_access_ctxt* ctxt, void* arg) {
    return static_cast<CalendarService*>(arg)->OnCommand(ctxt);
  }

  std::chrono::sys_seconds ToTime(const uint8_t* data) {
    uint32_t seconds;
    std::memcpy(&seconds, data, sizeof(seconds));
    return std::chrono::sys_seconds {std::chrono::seconds {seconds}};
  }
}

CalendarService::CalendarService(DateTime& dateTimeController)
  : dateTimeController {dateTimeController},
    mutex {xSemaphoreCreateMutex()},
    characteristicDefinition {{.uuid = &calendarDataCharUuid.u, .access_cb = CalendarCallback, .arg = this, .flags = BLE_GATT_CHR_F_WRITE},
                              {0}},
    serviceDefinition {{.type = BLE_GATT_SVC_TYPE_PRIMARY, .uuid = &calendarUuid.u, .characteristics = characteristicDefinition}, {0}} {
}

void CalendarService::Init() {
  ble_gatts_count_cfg(serviceDefinition);
  ble_gatts_add_svcs(serviceDefinition);
}

int CalendarService::OnCommand(struct ble_gatt_access_ctxt* ctxt) {
  std::array<uint8_t, eventHeaderBytes + MaxTitleBytes + MaxLocationBytes> data;
  const uint16_t size = OS_MBUF_PKTLEN(ctxt->om);
  if (size < messageHeaderBytes || size > data.size()) {
    return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
  }
  os_mbuf_copydata(ctxt->om, 0, size, data.data());

  const uint8_t version = data[1];
  if (version != 0) {
    return BLE_ATT_ERR_UNLIKELY;
  }

  switch (static_cast<MessageType>(data[0])) {
    case MessageType::Clear:
      xSemaphoreTake(mutex, portMAX_DELAY);
      eventCount = 0;
      xSemaphoreGive(mutex);
      return 0;
    case MessageType::Event: {
      const uint8_t titleBytes = size < eventHeaderBytes ? 0 : data[11];
      if (size < eventHeaderBytes + titleBytes || titleBytes > MaxTitleBytes || size - eventHeaderBytes - titleBytes > MaxLocationBytes) {
        return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
      }
      Event event {.start = ToTime(&data[2]), .end = ToTime(&data[6]), .allDay = (data[10] & 1) != 0, .title = {}, .location = {}};
      const auto* title = data.begin() + eventHeaderBytes;
      std::copy(title, title + titleBytes, event.title.begin());
      std::copy(title + titleBytes, data.cbegin() + size, event.location.begin());

      xSemaphoreTake(mutex, portMAX_DELAY);
      if (eventCount < MaxEvents) {
        events[eventCount++] = event;
      }
      xSemaphoreGive(mutex);
      return 0;
    }
  }
  return BLE_ATT_ERR_UNLIKELY;
}

std::optional<CalendarService::Event> CalendarService::Upcoming(uint8_t skip) const {
  const auto now = dateTimeController.CurrentDateTime();
  std::optional<Event> upcoming;
  xSemaphoreTake(mutex, portMAX_DELAY);
  const auto* end = events.begin() + eventCount;
  const auto* event = std::find_if(events.begin(), end, [&](const Event& candidate) {
    return candidate.end > now && skip-- == 0;
  });
  if (event != end) {
    upcoming = *event;
  }
  xSemaphoreGive(mutex);
  return upcoming;
}
