# Ticket Booking System with Waiting List (C++ / Qt)

SWE210 Data Structures team project — **Team 31**.

A desktop ticket-booking application built on manually implemented data structures
(dynamic array, FIFO queue, hash map) with a Qt Widgets GUI. Events have a limited
number of tickets; when an event is full, customers join a waiting list and are promoted
automatically, first come first served, when a confirmed booking is cancelled. All
events and bookings are saved to a text file and restored on the next start.

See [`docs/USE_CASES.md`](docs/USE_CASES.md) for three realistic use cases and
[`Person5_Validation_FileIO/PART5_GUIDE.md`](Person5_Validation_FileIO/PART5_GUIDE.md)
for the complete guide to the validation and file I/O part.

---

## Team and modules

| Folder | Owner | Files |
|---|---|---|
| `Person1_Events` | Person 1 | `DynamicArray.h`, `Event.h`, `Event.cpp`, `TicketSystem_Events.cpp` |
| `Person2_WaitingList` | Person 2 | `Queue.h`, `TicketSystem_WaitingList.cpp` |
| `Person3_HashMap_Search` | Person 3 | `HashMap.h`, `TicketSystem_Search.cpp` |
| `Person4_Booking` | Person 4 | `Customer.h/.cpp`, `Booking.h/.cpp`, `TicketSystem.h`, `TicketSystem_Booking.cpp` |
| `Person5_Validation_FileIO` | Person 5 | `TicketSystem_Validation.cpp`, `TicketSystem_FileIO.cpp`, `PART5_GUIDE.md` |
| `Shared_GUI_and_Build` | shared | `MainWindow.h/.cpp`, `main.cpp` |
| `tests` | Person 5 | `test_part5.cpp` |
| `docs`, `examples` | Person 5 | `USE_CASES.md`, `sample_data.txt` |

The `TicketSystem` class is declared once in `Person4_Booking/TicketSystem.h`. Its member
functions are split across the `TicketSystem_*.cpp` files, one group per person, so
nobody edits another person's code. The GUI only collects input and displays results;
all logic lives in `TicketSystem`.

---

## Data structures used

| Structure | Where | Implementation | Key operations |
|---|---|---|---|
| **DynamicArray&lt;T&gt;** | `Person1_Events/DynamicArray.h` | manually resizable array, doubles capacity when full | `add` O(1) amortised, `insertAt`/`removeAt` O(n), `at` O(1), `indexOf` O(n) |
| **Queue&lt;T&gt;** | `Person2_WaitingList/Queue.h` | singly linked list with `head` and `tail` pointers | `enqueue`/`dequeue`/`front` O(1), `remove(value)` from the middle O(n) |
| **HashMap&lt;V&gt;** | `Person3_HashMap_Search/HashMap.h` | array of buckets with separate chaining (linked lists), polynomial rolling hash `h = h*31 + c`, rehashes (doubles) when load factor > 0.75 | `insert`/`get`/`contains`/`update`/`remove` average O(1) |

How the system uses them:

- `DynamicArray<Event*> events` — all events, in creation order.
- `HashMap<Booking> bookings` — `bookingId → Booking`; every booking ever made
  (Confirmed, Waiting or Cancelled), used for O(1) booking-ID search.
- `HashMap<std::string> activeBookings` — `"customerId|eventId" → bookingId` for active
  (Confirmed or Waiting) bookings only; enforces one active booking per customer per event.
- `Queue<std::string>` inside every `Event` — the FIFO waiting list of booking IDs.
- `int nextBookingNumber` — generates unique sequential booking IDs `B1`, `B2`, ...

---

## Features

- **Add event** — ID, name, date (`YYYY-MM-DD`), ticket capacity. The date must be a real
  calendar date strictly after today; capacity must be positive; IDs must be unique.
- **Display events** — capacity, confirmed count, remaining tickets and waiting-list size.
- **Book ticket** — validates customer ID, name and phone; confirms the booking if a
  ticket is available, otherwise adds it to the back of the waiting list. A customer
  cannot hold two active bookings for the same event.
- **Cancel confirmed booking** — cancels the booking, frees the ticket and immediately
  promotes the first waiting customer (FIFO) to Confirmed.
- **Cancel waiting-list request** — removes a waiting request from anywhere in the queue
  without changing the order of the others.
- **Search booking** — by booking ID (hash map, average O(1)) or by customer ID.
- **Confirmed bookings / Waiting list** — per-event tables; waiting list shows positions.
- **Automatic save/load** — every successful action is saved to `ticket_data.txt`; the
  file is loaded automatically when the application starts.
- **Input validation** — phone numbers: digits, spaces, `-`, optional leading `+`, 7–15
  digits; dates: complete `YYYY-MM-DD` real dates after today; whitespace trimmed.

---

## Validation and data file

Implemented by Person 5 in `Person5_Validation_FileIO/`:

- `trim` — removes leading/trailing whitespace from user input.
- `isValidPhone` — only digits, spaces, `-`, and `+` at the start; 7–15 digits; max 25 chars.
- `isValidFutureDate` — format, real calendar date (including leap years), strictly after today.
- `saveToFile` / `loadFromFile` — persistence.

`ticket_data.txt` contains one record per line, fields separated by `|`:

```
EVENT|eventId|name|date|capacity
BOOKING|bookingId|customerId|name|phone|eventId|status|sequence
```

Bookings are written in creation order (`sequence`), so waiting queues are rebuilt in
exactly the same FIFO order. On load, every line is validated; corrupt, duplicate or
inconsistent lines are skipped without affecting the valid records, and
`nextBookingNumber` is restored so new bookings never reuse old IDs. A missing file on
the first run is normal — the system starts empty. The file is runtime data and is
ignored by git.

`examples/sample_data.txt` is ready-to-use demo data: copy it to `ticket_data.txt` in the
folder where the application runs (or the build directory) and start the app.

---

## Project structure

```
TicketBookingSystem/
├── CMakeLists.txt              # core library + optional Qt GUI + tests
├── TicketBookingSystem.pro     # Qt Creator project
├── Person1_Events/             # DynamicArray, Event, addEvent & display operations
├── Person2_WaitingList/        # Queue, promotion, cancellations & waiting list
├── Person3_HashMap_Search/     # HashMap, key building, sorting & search
├── Person4_Booking/            # Customer, Booking, TicketSystem declaration & bookTicket
├── Person5_Validation_FileIO/  # validation, save/load, PART5_GUIDE.md
├── Shared_GUI_and_Build/       # Qt MainWindow and main
├── tests/test_part5.cpp        # automated tests for validation + file I/O
├── docs/USE_CASES.md           # realistic use case scenarios
└── examples/sample_data.txt    # demo data file
```

---

## Build and run

Requirements: a C++17 compiler. The GUI additionally requires **Qt 5 or Qt 6 (Widgets)**.

### Qt Creator (recommended for the GUI)

Open `TicketBookingSystem.pro`, select a Qt kit and press **Run**.

### CMake with Qt

```bash
cmake -S . -B build
cmake --build build
```

Then run `TicketBookingGUI` (on Windows: `build\TicketBookingGUI.exe`; some generators
put it in `build\Debug\` or `build\Release\`). The application reads/writes
`ticket_data.txt` in its working directory.

### Core tests without Qt

The business logic and tests do not need Qt:

```bash
cmake -S . -B build -DBUILD_GUI=OFF
cmake --build build
ctest --test-dir build --output-on-failure
```

Expected result: **357 / 357 checks passed** (see `tests/test_part5.cpp` and the guide for
what is covered).

---

## Tests

`tests/test_part5.cpp` exercises the public `TicketSystem` API without the GUI:

1. Date validation — invalid formats, impossible dates, non-leap February 29, today and
   yesterday rejected; tomorrow and a real future leap day accepted; trimming.
2. Phone validation — valid and invalid formats; rejected bookings leave no record and
   do not consume booking IDs.
3. Full save/load round trip — exact file format and ordering, rebuilt events, counters,
   confirmed lists, FIFO waiting queues, all statuses, search, idempotent re-save,
   continuing IDs and promotions after reload.
4. Missing file, empty file, unwritable path.
5. Corrupt/hand-edited file with CRLF endings, garbage lines, duplicates, unknown
   events/statuses, invalid phones, over-capacity and out-of-order valid records.
6. Field sanitisation (newlines cannot break the record format).

---

## Use case scenarios (summary)

1. **MIU Music Club concert** — students book seats at the campus activities booth; the
   coordinator adds the concert, overflow students join the waiting list, a cancellation
   automatically promotes the first waiting student, and all lists survive between
   sessions.
2. **IEEE hands-on AI workshop** — limited lab seats; the organizer registers students,
   drops are filled automatically from the FIFO waiting list, and the confirmed list is
   used for attendance on workshop day.
3. **Campus cinema box-office counter** — walk-in bookings across staff shifts; the next
   shift opens the app to the same saved data, searches any booking instantly, and phone
   cancellations promote waiting customers fairly.

Full versions: [`docs/USE_CASES.md`](docs/USE_CASES.md).
