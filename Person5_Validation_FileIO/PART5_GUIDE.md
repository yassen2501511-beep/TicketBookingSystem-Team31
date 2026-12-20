# Person 5 — Validation & File I/O: Complete Guide

This is everything needed to understand, explain and demonstrate Part 5 of the
Ticket Booking System project.

| Item | Details |
|---|---|
| Owner | Person 5 |
| Files | `Person5_Validation_FileIO/TicketSystem_Validation.cpp`, `Person5_Validation_FileIO/TicketSystem_FileIO.cpp` |
| Tests | `tests/test_part5.cpp` (357 checks, no Qt needed) |
| Evaluation weight | "Using files to read and save data in the DS" — 10% |

The `TicketSystem` class is declared once in `Person4_Booking/TicketSystem.h`. Every
member function is written in the folder of the person who owns it. Part 5 implements
the six private/public members declared for it:

```
trim                        (private, validation helper)
isValidPhone                (private, validation helper)
isValidFutureDate           (private, validation helper)
splitLine                   (private, file parsing helper)
saveToFile                  (public)
loadFromFile                (public)
```

---

## 1. Validation — `TicketSystem_Validation.cpp`

Validation runs **before** any data structure is changed. If an input is invalid, the
operation returns `{false, message}` and the events array, hash maps and queues stay
exactly as they were.

### `trim(text)` — cleaning user input

Removes every whitespace character (space, tab, `\r`, `\n`) from the beginning and end
of the string, while keeping spaces inside.

| Input | Output |
|---|---|
| `"  Jazz Night  "` | `"Jazz Night"` |
| `"  2027-01-15\r\n"` | `"2027-01-15"` |
| `"   "` | `""` |

It is used by `addEvent`, `bookTicket`, `cancelConfirmedBooking`,
`cancelWaitingRequest`, `searchByBookingId`, `searchByCustomerId` and by
`loadFromFile` on every field. Time cost: **O(L)** in the length of the text.

### `isValidPhone(phone)` — checking a phone number

Rules implemented (in order):

1. Not empty and at most 25 characters.
2. Only digits `0-9`, spaces, `-` and `+` are allowed. Any letter or tab is rejected.
3. `+` may appear only at the very first position (e.g. `+20 100 123 4567`).
4. The number must contain between **7 and 15 digits** (15 is the maximum length of a
   real international phone number).

| Phone | Result | Why |
|---|---|---|
| `01012345678` | valid | 11 digits |
| `+20 100 123 4567` | valid | leading `+`, spaces, 12 digits |
| `123-456-7890` | valid | dashes, 10 digits |
| `1234567` | valid | 7 digits (minimum) |
| `+123456789012345` | valid | 15 digits (maximum) |
| `123456` | invalid | only 6 digits |
| `1234567890123456` | invalid | 16 digits (too many) |
| `010ABC4567` | invalid | contains letters |
| `0100+1234567` | invalid | `+` not at the start |
| `0100\t1234567` | invalid | tab is not allowed |

Time cost: **O(L)**.

### `isValidFutureDate(date, errorMessage)` — checking an event date

Three checks, each with its own clear error message:

1. **Format:** exactly 10 characters, digits with dashes at positions 4 and 7:
   `YYYY-MM-DD`. Something like `2027-1-5`, `05-01-2027` or `2027/01/05` fails here.
2. **Real calendar date:**
   - month between 1 and 12, year at least 1;
   - the day must exist in that month (April has 30 days, February has 28 or **29 in a
     leap year**). Leap years are detected with
     `(year % 4 == 0 && year % 100 != 0) || year % 400 == 0`.
   - Examples rejected: `2027-04-31`, `2027-02-29` (2027 is not a leap year),
     `2028-02-29` is accepted, `2027-13-01`, `2027-02-00`.
3. **Strictly after today:** today's local date and the entered date are each converted
   to one number `YYYYMMDD` (e.g. `20261219`). The event is accepted only if
   `dateNumber > todayAsNumber()`. Today and yesterday are rejected; tomorrow is accepted.

Why `YYYYMMDD`? For dates in that form, numeric order is the same as chronological
order, so no complicated difference calculation is needed. Time cost: **O(1)**.

---

## 2. File I/O — `TicketSystem_FileIO.cpp`

### 2.1 File format

Plain text, **one record per line**, fields separated by `|`:

```
EVENT|eventId|name|date|capacity
BOOKING|bookingId|customerId|name|phone|eventId|status|sequence
```

`status` is `Confirmed`, `Waiting` or `Cancelled`. `sequence` is the creation order
(1, 2, 3, ...) and is also the number inside the booking ID (`B7` has sequence 7).
Example (`examples/sample_data.txt`):

```
EVENT|EV1|MIU Music Club Concert|2027-01-15|3
EVENT|EV2|IEEE Hands-on AI Workshop|2027-02-20|2
BOOKING|B1|S1001|Ali Hassan|01001234567|EV1|Confirmed|1
BOOKING|B4|S1004|Mona Samir|01004567890|EV1|Waiting|4
BOOKING|B10|S3002|Salma Adel|01001112223|EV3|Cancelled|10
```

The application always saves to `ticket_data.txt` in the program's working directory.
`ticket_data.txt` is listed in `.gitignore` because it is runtime data, not source code.

### 2.2 `splitLine(line, parts)`

Splits one line at every `|` and appends each part to a `DynamicArray<std::string>`
(the project's own dynamic array, not `std::vector`). A final empty part is still added
after a trailing `|`, so the number of parts is always `number of separators + 1`.
Later the loader trims every part. Time cost: **O(L)** for a line of length L (amortised
because `DynamicArray::add` is amortised O(1)).

### 2.3 `saveToFile(filename)` — writing the data structures to disk

```
Step 1: open filename for writing (binary mode, truncate).
        If it cannot be opened -> return false.
Step 2: for i = 0 .. events.size()-1:
            write EVENT|id|name|date|capacity
        (events is DynamicArray<Event*>; insertion order is preserved)
Step 3: collect every Booking* from the HashMap<Booking> bookings
        into a DynamicArray<Booking*> with bookings.collectValues(all).
        A hash map has no meaningful order, so sort the array by sequence
        with the existing sortBySequence(all) helper (insertion sort).
Step 4: for each booking in sequence order write
            BOOKING|bookingId|customerId|name|phone|eventId|status|sequence
Step 5: flush the stream, return out.good() (false if any write failed, e.g. disk full).
```

**Why sort by sequence?** Bookings live in a hash map, which stores them in bucket
order. The waiting queues are FIFO queues of booking IDs in creation order. Writing
bookings in creation order means the waiting queues can later be rebuilt in exactly the
same order. Insertion sort is stable, so two records can never be swapped.

**Sanitising (`toField`):** every text field is written through a small helper that
turns `|`, `\n` and `\r` into spaces. Input validation already rejects `|` in names and
IDs; this is a second line of defence so that odd characters can never split a record
into two lines or create an extra field. (Tested: a customer named `"Ali\nKhan"` is saved
as `Ali Khan`.)

**Binary mode:** the file is opened with `std::ios::binary`, so `\n` is written as a
single LF byte on Windows as well as on Linux/macOS. The file is identical everywhere.

### 2.4 `loadFromFile(filename)` — rebuilding the data structures from disk

Called once by `MainWindow`'s constructor on an empty system.

```
Step 0: if the system already contains events/bookings -> return false (must load into empty system).
        open filename for reading (binary). If it does not exist / cannot be opened -> return false.
        (A missing file is normal on the very first run; the program starts empty.)
Step 1: read the file line by line. For each line:
          - splitLine into parts, trim every part (trim also removes a trailing '\r'
            from CRLF files written by Windows editors)
          - skip blank lines
          - EVENT line (exactly 5 parts):
                keep it only if the ID and name are not empty, the ID is not already
                used by a loaded event, the date is a real calendar date (format +
                calendar check; a PAST date is allowed here), and capacity is a whole
                number >= 1. Otherwise skip the line.
                Valid -> events.add(new Event(id, name, date, capacity)).
          - BOOKING line (exactly 8 parts):
                keep it only if bookingId, customerId and name are not empty, the
                phone passes isValidPhone, the status text is one of
                Confirmed/Waiting/Cancelled, the event ID exists in the loaded events,
                and sequence is a whole number >= 1. Otherwise skip the line.
                Valid -> append to a temporary DynamicArray<RawBooking> records.
          - any other line (garbage, unknown tag, wrong number of fields) is ignored.
Step 2: sort `records` by sequence (insertion sort, stable) -> creation order.
Step 3: replay the records in that order:
          a. skip if bookingId already exists (duplicate ID cannot overwrite a booking)
          b. Confirmed: skip if the event is full (confirmed count would exceed capacity)
          c. Confirmed or Waiting: skip if activeBookings already contains
             makeKey(customerId, eventId) (one active booking per customer per event)
          d. otherwise ACCEPT the record:
               bookings.insert(bookingId, Booking(...))      // HashMap: id -> Booking
               Confirmed -> event->addConfirmed()
                            activeBookings.insert(key, bookingId)
               Waiting   -> event->getWaitingList().enqueue(bookingId)  // FIFO Queue
                            activeBookings.insert(key, bookingId)
               Cancelled -> nothing else (history only; not active)
          e. bump nextBookingNumber:
               if sequence >= nextBookingNumber: nextBookingNumber = sequence + 1
               if number in "B<number>" >= nextBookingNumber: nextBookingNumber = idNumber + 1
Step 4: return true.
```

### 2.5 How the loaded lines rebuild every data structure

| Structure in `TicketSystem` | How `loadFromFile` rebuilds it |
|---|---|
| `DynamicArray<Event*> events` | one `new Event(...)` per valid `EVENT` line, in file order |
| `Event::confirmedBookings` | incremented with `addConfirmed()` for each accepted `Confirmed` booking |
| `Event::waitingList` (`Queue<std::string>`) | each accepted `Waiting` booking is `enqueue`d in sequence order → identical FIFO order to before saving |
| `HashMap<Booking> bookings` | `insert(bookingId, Booking(...))` for every accepted booking, including Cancelled and already-promoted history |
| `HashMap<std::string> activeBookings` | `insert("customerId|eventId", bookingId)` for accepted bookings whose status is Confirmed or Waiting only |
| `int nextBookingNumber` | one more than the largest sequence and largest `B<number>` seen, so the next booking gets a fresh ID |

**Why not save the hash maps or queues directly?** They are *derived* from the list of
events and bookings. Saving only the source records keeps the file small and human
readable, and rebuilding the rest guarantees there is no stale state. The cost is a
single pass over the file at start-up.

**Why keep cancelled bookings in the file?** They are part of the history, can be found
with **Search Booking**, and `bookings` is defined as "every booking ever made". The
`Cancelled` status is what keeps them out of `activeBookings`, so the customer is free
to book the same event again later.

**Why reject unknown status text instead of treating it as Cancelled?** If the file was
edited and contains a typo, silently marking a real confirmed ticket as cancelled would
be worse than skipping the corrupt line.

### 2.6 What happens in each situation

| Situation | Behaviour |
|---|---|
| First run, `ticket_data.txt` does not exist | `loadFromFile` returns `false`; system starts empty; GUI ignores the return value |
| File exists but is empty | loads successfully, system stays empty |
| Save to an unwritable path / disk full | `saveToFile` returns `false`; GUI shows "Could not save the data file." |
| Corrupt or hand-edited line | skipped; all valid lines around it still load |
| Duplicate event ID in file | second line skipped |
| Duplicate booking ID in file | second line skipped, first booking is not overwritten |
| Booking of an unknown event | skipped |
| Confirmed booking beyond the event's capacity | skipped |
| Second active booking for the same customer and event | skipped |
| Waiting booking | loaded even if the event is not full (the file is treated as the saved truth) |
| Lines stored out of creation order | sorted by sequence before replaying, so queues and capacity checks are still correct |
| Event line with a date in the wrong format or an impossible day | skipped |
| Booking with empty name/ID or invalid phone | skipped |
| CRLF line endings, blank lines, surrounding spaces | handled (CR stripped, fields trimmed, blank lines ignored) |
| `loadFromFile` called on a non-empty system | returns `false`, system unchanged |
| Event date that is now in the past | loaded normally (it was valid when created; only the format/calendar is checked) |
| Booking ID of a non-standard form (e.g. `BAD`) | loaded; the next ID is still driven by its sequence |
| Next booking after reload | continues after the highest ID/sequence, e.g. `B9` in file → next is `B10` |

### 2.7 Complexity summary

Let E = number of events, B = number of bookings, L = field/line length.

| Operation | Time | Space |
|---|---|---|
| `trim` | O(L) | O(L) for the returned string |
| `isValidPhone` | O(L) | O(1) |
| `isValidFutureDate` | O(1) | O(1) |
| `splitLine` | O(L) | O(L) (number of characters stored in parts) |
| `saveToFile` | O(E + B + buckets) to walk the data, plus O(B²) worst case for the insertion sort (fast for the small lists the project expects) | O(B) temporary array |
| `loadFromFile` | O(F + E·B + B²) worst case (F = file characters; each booking looks up its event with linear `findEvent` O(E), hash lookups average O(1), insertion sort O(B²)) | O(F) transient line buffer + O(B) records |

Insertion sort is the existing helper from Person 3 and is intended for small lists;
with a few dozen bookings it is effectively instant. Hash map operations used during
load (`contains`, `insert`, `get`) are average **O(1)** thanks to separate chaining and
rehashing in Person 3's `HashMap`.

Grouping the file functions into the existing public API means the GUI did not need
any new calls: it already calls `system.loadFromFile(DATA_FILE)` in `MainWindow`'s
constructor and `saveData()` → `system.saveToFile(DATA_FILE)` after every successful
operation.

---

## 3. How Part 5 connects to the rest of the project

| Caller | Function from Part 5 | Effect |
|---|---|---|
| `TicketSystem::addEvent` (Person 1) | `trim`, `isValidFutureDate` | rejects empty IDs/names/dates, `|`, bad formats, impossible dates, today/past dates; nothing is added on failure |
| `TicketSystem::bookTicket` (Person 4) | `trim`, `isValidPhone` | trims event/customer ID, name, phone; rejects invalid phone before any booking ID is consumed |
| `cancelConfirmedBooking`, `cancelWaitingRequest` (Person 2) | `trim` | customer can type IDs with extra spaces |
| `searchByBookingId`, `searchByCustomerId` (Person 3) | `trim` | searching `"  B3  "` works |
| `MainWindow` constructor | `loadFromFile("ticket_data.txt")` | restores everything on start-up |
| `MainWindow::saveData` after every successful action | `saveToFile("ticket_data.txt")` | persists after add/book/cancel |
| `loadFromFile`, `saveToFile` themselves | `splitLine`, `trim`, `isValidPhone`, `makeKey`, `sortBySequence`, `findEvent` | parse, validate, rebuild |

So Part 5 is both the **gatekeeper** (bad input never reaches the data structures) and
the **memory** (the data structures survive closing the program).

---

## 4. Tests — `tests/test_part5.cpp`

The tests link against the same core library as the GUI and use only the public
`TicketSystem` API (no GUI, no Qt). Output of a successful run:

```
Running Part 5 tests (validation + file I/O)...
  testDateValidation
  testPhoneValidation
  testRoundTrip
  testFileBasics
  testLoaderRobustness
  testSaveSanitizesFields

357 / 357 checks passed.
ALL PART 5 TESTS PASSED.
```

What each group verifies:

1. **testDateValidation** — 14 bad formats/dates (including today, yesterday, non-leap
   Feb 29, April 31, month 13, letters), each rejected with an "Invalid date" message
   and no event stored; trimming of ID/name/date; tomorrow accepted; a real future
   leap day accepted; duplicate ID and non-positive capacity rejected.
2. **testPhoneValidation** — 6 valid formats with trimming, 11 invalid formats; rejected
   bookings leave no record and do not consume booking IDs; the next valid booking is
   exactly `B7`.
3. **testRoundTrip** — builds a full scenario (2-ticket event, waiting list, promotion on
   cancellation, waiting cancellation, cancelled history, other events), saves, checks
   the exact file content and ordering, loads into a fresh system, verifies events,
   counters, confirmed lists, FIFO waiting order, statuses of all 9 bookings, search by
   ID/customer, identical re-save, refusal to load on non-empty system, continuing IDs
   (`B10`, `B11`), promotion after load, and a second save/load cycle.
4. **testFileBasics** — missing file, empty file, unwritable path.
5. **testLoaderRobustness** — a CRLF file full of 20+ corrupted/duplicate/out-of-order
   lines: only the valid records load, invariants hold, the duplicate does not overwrite,
   the waiting order is right, new IDs continue safely (`B21`, `B22`), and a file with
   only garbage loads as an empty system whose first booking is `B1`.
6. **testSaveSanitizesFields** — newline in a customer name cannot break the file format;
   `|` in a name is rejected at booking time.

### How to run the tests

Without Qt (works on any machine with CMake and a C++17 compiler):

```bash
cmake -S . -B build -DBUILD_GUI=OFF
cmake --build build
ctest --test-dir build --output-on-failure
```

Or with g++ directly:

```bash
g++ -std=c++17 ^
  -IPerson1_Events -IPerson2_WaitingList -IPerson3_HashMap_Search ^
  -IPerson4_Booking -IPerson5_Validation_FileIO ^
  tests/test_part5.cpp ^
  Person1_Events/Event.cpp Person1_Events/TicketSystem_Events.cpp ^
  Person2_WaitingList/TicketSystem_WaitingList.cpp ^
  Person3_HashMap_Search/TicketSystem_Search.cpp ^
  Person4_Booking/Booking.cpp Person4_Booking/Customer.cpp Person4_Booking/TicketSystem_Booking.cpp ^
  Person5_Validation_FileIO/TicketSystem_Validation.cpp Person5_Validation_FileIO/TicketSystem_FileIO.cpp ^
  -o test_part5.exe
```

---

## 5. Demo script for the discussion (5 minutes)

1. **Prepare data:** copy `examples/sample_data.txt` to `ticket_data.txt` in the folder
   where the application runs (the build folder / Qt Creator working directory).
2. **Start the application.** Open **Display Events**: three events are already there
   from the file — `EV1` shows 3 confirmed / 0 remaining / 2 waiting, `EV2` shows 2/0/1,
   `EV3` shows 1/49/0. That is `loadFromFile` rebuilding the dynamic array, counters and
   queues.
3. **Show the waiting list:** open **Waiting List**, select `EV1`: position 1 is
   `B4 Mona Samir`, position 2 is `B5 Karim Fathy`. This order was restored by sorting
   bookings by sequence and re-enqueueing them.
4. **Show automatic promotion:** open **Cancel Confirmed**, select `EV1`, enter `S1002`,
   confirm. The message says Sara's booking was cancelled and Mona (`B4`) was promoted
   and is now CONFIRMED. The waiting list now starts with `B5`. This is Person 2's queue
   logic operating on data that Part 5 restored.
5. **Show waiting cancellation:** **Cancel Waiting**, `EV1`, `S1005` → Karim removed.
6. **Show a new booking:** **Book Ticket** on `EV1`, ID `S1006`, name `Test Student`,
   phone `01001112224` → event is full, so the system adds a waiting-list entry `B11`
   at position 1. The ID is `B11` because `nextBookingNumber` was restored as 11 from the
   file (the highest booking is `B10`).
7. **Show persistence:** open `ticket_data.txt` in a text editor — the new booking `B11`
   is the last line. Close and reopen the application: all changes are still there.
8. **Show validation:** **Add Event** with date `2026-02-30` or a past date → error
   message, no event added. Try **Book Ticket** with phone `12345` → error, no booking
   created. Try `+20 100 555 7777` → accepted.
9. **Show corrupt-file tolerance (optional):** add a junk line to `ticket_data.txt` and
   restart; the application still opens with all valid records.

---

## 6. Likely discussion questions and short answers

**Q: What exactly is your part of the project?**
A: Input validation (`trim`, `isValidPhone`, `isValidFutureDate`) and persistence
(`splitLine`, `saveToFile`, `loadFromFile`), plus automated tests and documentation. It
is worth 10% of the evaluation ("Using files to read and save data in the DS").

**Q: Which data structures does your part use?**
A: `DynamicArray<Event*>` for the events and for `collectValues` results,
`HashMap<Booking>` for bookings by ID, `HashMap<std::string>` for active bookings by
`customerId|eventId`, `Queue<std::string>` inside each event for the waiting list, and
`DynamicArray<std::string>` for line parts. Saving walks the array and hash map; loading
rebuilds the array, both hash maps, every event's counter and queue, and the booking ID
counter.

**Q: Why do you need validation? Can't the GUI be trusted?**
A: No. The GUI is only one caller; the core can also be called from tests or another
interface, and users can type anything. Invalid data would break invariants (e.g. an
event on an impossible date, a phone with letters stored in the file, a booking on a
non-existent event). Validation before mutation keeps "nothing changed on failure".

**Q: Explain `saveToFile` in one minute.**
A: Open the file, write one `EVENT` line per event from the dynamic array, collect all
bookings from the hash map into a dynamic array, sort by sequence (creation order),
write one `BOOKING` line per booking, flush, and return whether the stream is still good.

**Q: Why do you sort by sequence before writing bookings? Why not just iterate the hash map?**
A: Hash map iteration order depends on hashing and buckets, not on time. The waiting
queue is FIFO by creation order, so we must write bookings in creation order. Sorting by
sequence guarantees that; it also makes the file deterministic and easy to read.

**Q: Explain `loadFromFile`. Why two passes?**
A: First pass reads and validates lines, creating events and collecting valid booking
records in a dynamic array. Then we sort those records by sequence and replay them in
creation order, because the capacity check for `Confirmed`, the one-active-booking check
and the waiting queue order all depend on the order in which bookings were made. This
also makes loading tolerant to lines stored in any order.

**Q: Why rebuild the derived structures instead of saving them?**
A: `confirmedBookings`, `activeBookings`, the waiting queues and `nextBookingNumber` are
all derivable from the event and booking records. Rebuilding them means the file is a
small single source of truth, and it is impossible to load a confirmed counter that
disagrees with the list of bookings.

**Q: How do you restore the waiting list in the right order?**
A: While replaying bookings in sequence order, every accepted `Waiting` booking is
enqueued at the back of its event's queue. Since new waiters always join at the back and
promotion always removes the front, creation order among the remaining waiting bookings
is exactly the queue order.

**Q: What happens to cancelled bookings?**
A: They are saved with status `Cancelled`, loaded into `bookings` for history and search,
and deliberately **not** added to `activeBookings` or to any queue. That is why a
customer can book the same event again later and why the duplicate-active check ignores
old cancelled records.

**Q: How do you make sure booking IDs don't repeat after a restart?**
A: The loader sets `nextBookingNumber` to one more than the largest sequence and the
largest number inside any `B<number>` booking ID. After loading `B1..B10`, the next
booking is `B11`. The test checks `B10`, `B11` after reloading a file ending at `B9`,
and `B21`, `B22` for a file with high IDs.

**Q: What if the first run has no data file?**
A: `loadFromFile` returns `false`, which simply means "nothing to load". The GUI starts
with an empty system. After the first successful action, `ticket_data.txt` is created.

**Q: What if the data file is corrupted or edited by hand?**
A: Every line is checked: field count, non-empty IDs/name, real date with correct
format, positive integer capacity/sequence, valid phone, known status, existing event,
no duplicate IDs, capacity not exceeded, one active booking per customer per event. Bad
lines are skipped and everything valid still loads. The tests contain a file with more
than 20 bad lines.

**Q: Why does `loadFromFile` accept past event dates while `addEvent` rejects them?**
A: The "strictly after today" rule applies when creating an event. An event created for
a future date will naturally become a past date later, and its bookings must still load
correctly after that. So the loader checks only that the date is a real calendar date in
the right format.

**Q: Why are you writing the file in binary mode?**
A: In text mode Windows converts every `\n` to `\r\n`, so the file would differ between
systems and a `\r` can end up at the end of the last field when files move between
systems. Binary mode keeps plain `\n` everywhere; the loader also strips `\r` so files
written by Windows editors or older versions still load.

**Q: What if saving fails (disk full, read-only folder)?**
A: `saveToFile` checks that the file opened and that the stream is still good after
flushing, and returns `false`. The GUI then shows "Could not save the data file." The
in-memory data is not destroyed; the user can fix the problem and save again on the next
action.

**Q: Why sanitise fields when saving if validation already rejects `|`?**
A: Defence in depth. Validation covers names and IDs from the normal operations, but a
newline could still arrive through some other path (the test uses a name with a newline).
Replacing `|`, `\r`, `\n` with spaces inside `saveToFile` guarantees the file structure
can never be broken, no matter what strings are in memory.

**Q: How do you handle leap years?**
A: February gets 29 days when `(year % 4 == 0 && year % 100 != 0) || year % 400 == 0`.
So 2028-02-29 is valid, 2027-02-29 and 1900-02-29 are not, and 2000-02-29 is valid.

**Q: What is the time complexity of your file operations?**
A: Saving is linear in events and bookings plus the sort (insertion sort O(B²) worst
case, on lists meant to be small). Loading is linear in file size plus hash lookups
(average O(1)) and the sort, with a linear `findEvent` per booking. Memory is linear in
the number of records.

**Q: How does the GUI use your functions?**
A: `MainWindow`'s constructor calls `system.loadFromFile("ticket_data.txt")`; after
every successful add/book/cancel it calls `saveData()` which calls
`system.saveToFile("ticket_data.txt")`. `addEvent` and `bookTicket` call the validation
helpers before touching the data structures. The GUI itself contains no validation or
file logic.

**Q: How do you know it all works?**
A: `tests/test_part5.cpp` runs 357 checks through the public `TicketSystem` API covering
valid and invalid dates, phones, full save/load round trips, continuing operations after
reload, corrupt files, missing files, unwritable paths and field sanitisation. It builds
and runs without Qt, and it also passes against the teammate's committed Person 4
implementation.

**Q: What was the hardest part?**
A: Thinking about what can go wrong in a hand-edited file without letting the loader
create an inconsistent state: the ordering dependency (why booking lines are sorted by
sequence and replayed in two passes), not overwriting a booking with a duplicate ID, not
double-counting confirmed seats, and keeping IDs unique afterwards. Writing the corrupt
file test made each of these cases explicit.
