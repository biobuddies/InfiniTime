# Calendar Service

## Introduction

The Calendar Service receives upcoming events from the companion app for the Agenda app.
Events stay in RAM, so companion apps should send them after each connection, time zone change, and calendar change.

## Service

The service UUID is `00060000-78fc-48fe-8e23-433b3a1942d0`.

## Characteristics

### Calendar data (UUID 00060001-78fc-48fe-8e23-433b3a1942d0)

To replace the agenda, write one Clear message, then one Event message per event, ordered by start time.
InfiniTime keeps the first 12 events and ignores the rest.

Integers are little endian. All messages start with a 2-byte header:

- [0] Message type:
  - `0`: Clear
  - `1`: Event
- [1] Message version = `0`

#### Event

- [2]..[5]: Start (unsigned 32 bits, number of seconds elapsed since 1 JAN 1970) in local time, using the offset in effect at the start
- [6]..[9]: End, exclusive, in the same format, using the offset in effect at the end
- [10]: Flags
  - bit 0: all-day; start and end are midnights
- [11]: Title length in bytes (max 40)
- [12]..: Title (UTF-8), immediately followed by the location (UTF-8, max 32 bytes), which fills the rest of the message

InfiniTime rejects messages with other types, versions, or lengths.
