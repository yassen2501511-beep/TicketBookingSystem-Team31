// Owner: Person 5
// Part of the TicketSystem class (its member functions are spread over several .cpp files).
//
// FILE I/O
// --------
// The whole TicketSystem is saved as plain text so it survives closing the app.
//
// File format - one record per line, fields separated by '|':
//   EVENT|eventId|name|date|capacity
//   BOOKING|bookingId|customerId|name|phone|eventId|status|sequence
//
// Only events and bookings are stored. The other structures are derived from
// them and rebuilt by loadFromFile:
//   - Event::confirmedBookings      = number of Confirmed bookings of the event
//   - Event::waitingList (Queue)    = Waiting booking IDs, in creation order
//   - activeBookings (HashMap)      = "customerId|eventId" -> bookingId for
//                                     Confirmed/Waiting bookings only
//   - nextBookingNumber             = 1 + the highest booking number seen
#include "TicketSystem.h"
#include <cstdlib>   // atoi
#include <fstream>   // ifstream, ofstream
#include <string>

using namespace std;   // only in this .cpp (never in the headers)

namespace {

// toField: protect the file format from the value being written.
// A '|' would start a new field and '\n' or '\r' would start a new record, so
// they are replaced with a space. Input checks already reject them; this is a
// second line of defence (it also turns a stray newline in a name into a space).
string toField(const string& value) {
    string clean = value;
    for (size_t i = 0; i < clean.size(); ++i) {
        if (clean[i] == '|' || clean[i] == '\n' || clean[i] == '\r') clean[i] = ' ';
    }
    return clean;
}

// stripCarriageReturn: drop the '\r' left from Windows "\r\n" line endings.
// getline stops at '\n' and leaves the '\r' at the end of the line, so we remove
// it once here before splitting and trimming the line.
void stripCarriageReturn(string& line) {
    while (!line.empty() && line[line.size() - 1] == '\r') line.pop_back();
}

// Same Gregorian rule as in the validation file. It is repeated here because
// helpers in an anonymous namespace are private to one .cpp file.
bool isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

// isWellFormedDate: true if date looks like YYYY-MM-DD and is a real calendar
// date (same as layers 1 and 2 of isValidFutureDate).
//
// IMPORTANT: there is NO "after today" check here. An event created for a future
// date becomes a past event later, and its saved bookings must still load.
bool isWellFormedDate(const string& date) {
    // ---- shape: YYYY-MM-DD ----
    if (date.size() != 10 || date[4] != '-' || date[7] != '-') return false;
    for (size_t i = 0; i < date.size(); ++i) {
        if (i != 4 && i != 7 && (date[i] < '0' || date[i] > '9')) return false;
    }

    // ---- real calendar date ----
    int year = atoi(date.substr(0, 4).c_str());
    int month = atoi(date.substr(5, 2).c_str());
    int day = atoi(date.substr(8, 2).c_str());
    if (year < 1 || month < 1 || month > 12) return false;

    static const int days[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int maxDay = days[month - 1];
    if (month == 2 && isLeapYear(year)) maxDay = 29;   // leap-year February
    return day >= 1 && day <= maxDay;
}

// parsePositiveInt: read a positive whole number written with digits only.
//
//   "10"  -> true,  out = 10       "007" -> true, out = 7 (leading zeros OK)
//   "0"   -> false                 "-5" / "+5" / "3.5" / "12a" -> false
//
// At most 9 digits, so the value always fits in an int (no overflow). out is
// only changed when the function returns true.
bool parsePositiveInt(const string& text, int& out) {
    if (text.empty() || text.size() > 9) return false;
    int value = 0;
    for (size_t i = 0; i < text.size(); ++i) {
        if (text[i] < '0' || text[i] > '9') return false;
        value = value * 10 + (text[i] - '0');
    }
    if (value <= 0) return false;
    out = value;
    return true;
}

// bookingNumber: for a booking ID of the form "B<number>" return <number>
// ("B7" -> 7); for anything else ("BAD", "B", "B7x") return 0.
// Used only to push nextBookingNumber past the largest ID found in the file.
// Reusing parsePositiveInt gives the same digit, length and overflow checks.
// A weird ID is still loaded; it just contributes 0 here (sequence does the rest).
int bookingNumber(const string& bookingId) {
    int value = 0;
    if (bookingId.size() < 2 || bookingId[0] != 'B' ||
        !parsePositiveInt(bookingId.substr(1), value)) return 0;
    return value;
}

// RawBooking: the fields of one BOOKING line that passed validation, waiting to
// be applied. We cannot apply booking lines immediately because in the file
// they may be out of creation order, while capacity, the one-active-booking
// rule and the waiting-list order must be replayed in creation order.
struct RawBooking {
    string bookingId;
    string customerId;
    string customerName;
    string phone;
    string eventId;
    BookingStatus status = BookingStatus::Cancelled;
    int sequence = 0;
};

// sortRawBookings: stable insertion sort by sequence (creation order) ascending.
// Stability: the comparison is strict '>', so two records with the same sequence
// keep their file order. O(n^2), fine because a saved system has few bookings.
void sortRawBookings(DynamicArray<RawBooking>& list) {
    for (int i = 1; i < list.size(); ++i) {
        RawBooking current = list[i];
        int j = i - 1;
        // Move every bigger element one place right, then drop current in its gap.
        while (j >= 0 && list[j].sequence > current.sequence) {
            list[j + 1] = list[j];
            --j;
        }
        list[j + 1] = current;
    }
}

} // namespace

// splitLine: split a line at every '|' and ADD each piece to parts.
// It does not clear parts first (callers pass an empty DynamicArray).
// Always produces (number of '|') + 1 pieces:
//   "a|b|c" -> ["a","b","c"]     "a|" -> ["a",""]     "" -> [""]
void TicketSystem::splitLine(const string& line, DynamicArray<string>& parts) {
    string current;
    for (size_t i = 0; i < line.size(); ++i) {
        if (line[i] == '|') {
            parts.add(current);   // a separator ends the current field
            current = "";
        } else {
            current += line[i];
        }
    }
    parts.add(current);   // the last field has no separator after it
}

// saveToFile: write the whole system to filename (overwriting it).
//
// Returns false if the file cannot be opened or a write fails; true on success.
// The file is written in binary mode so '\n' stays one byte on every operating
// system (no automatic conversion to "\r\n").
//
// Steps:
//   1. open with truncate and return false if that fails;
//   2. write one EVENT line per event (events is a DynamicArray, already in
//      creation order);
//   3. collect every booking from the HashMap and sort them by sequence - the
//      HashMap has no meaningful order, and bookings must be in creation order
//      so waiting lists can be rebuilt in FIFO order on load;
//   4. flush the buffer and report whether the stream is still good.
bool TicketSystem::saveToFile(const string& filename) {
    ofstream out(filename.c_str(), ios::out | ios::binary | ios::trunc);
    if (!out) return false;

    // ---- EVENTS ----
    for (int i = 0; i < events.size(); ++i) {
        Event* e = events[i];
        out << "EVENT|" << toField(e->getId()) << "|" << toField(e->getName()) << "|"
            << toField(e->getDate()) << "|" << e->getCapacity() << "\n";
    }

    // ---- BOOKINGS ----
    // HashMap stores keys in bucket order, which is arbitrary. collectValues
    // gives us pointers to all bookings; sortBySequence (Person 3) puts them in
    // creation order.
    DynamicArray<Booking*> all;
    bookings.collectValues(all);
    sortBySequence(all);
    for (int i = 0; i < all.size(); ++i) {
        const Booking* b = all[i];
        out << "BOOKING|" << toField(b->getBookingId()) << "|" << toField(b->getCustomer().getId()) << "|"
            << toField(b->getCustomer().getName()) << "|" << toField(b->getCustomer().getPhone()) << "|"
            << toField(b->getEventId()) << "|" << b->getStatusText() << "|" << b->getSequence() << "\n";
    }

    out.flush();            // actually push buffered bytes to disk
    return out.good();      // false if any write failed (e.g. disk full)
}

// loadFromFile: rebuild the system from a file written by saveToFile.
//
// Returns false if the system is not empty (loading rebuilds from zero) or the
// file cannot be opened (normal on the very first run, the GUI then starts
// empty). Returns true otherwise, even if the file is empty or all garbage.
//
// Three phases:
//   Phase 1 - read and validate every line. Valid EVENT lines are added right
//             away; valid BOOKING lines are only stored in records[].
//   Phase 2 - sort records[] by sequence (creation order).
//   Phase 3 - replay the bookings in that order, rebuilding counters, waiting
//             queues, activeBookings and nextBookingNumber.
//
// Why validate so carefully? The file may be hand-edited or corrupted. A bad
// line is skipped; it must never create half-valid data or break a rule.
bool TicketSystem::loadFromFile(const string& filename) {
    // Loading rebuilds the structures from zero, so it is only valid on an empty system.
    if (events.size() > 0 || bookings.size() > 0) return false;

    ifstream in(filename.c_str(), ios::in | ios::binary);
    if (!in) return false;   // no file yet: the program simply starts empty

    DynamicArray<RawBooking> records;

    // ================= PHASE 1: read and validate lines =================
    string line;
    while (getline(in, line)) {
        stripCarriageReturn(line);

        // Split the line into fields, then trim every field (tolerates spaces
        // around values and around the tag). p is never empty: splitLine
        // always adds at least one piece.
        DynamicArray<string> p;
        splitLine(line, p);
        for (int i = 0; i < p.size(); ++i) p[i] = trim(p[i]);
        if (p[0].empty()) continue;   // blank line

        if (p[0] == "EVENT" && p.size() == 5) {
            // Fields: 0=EVENT 1=eventId 2=name 3=date 4=capacity
            int capacity = 0;
            if (p[1].empty() || p[2].empty()) continue;           // missing ID or name
            if (findEvent(p[1]) != nullptr) continue;             // duplicate event ID
            if (!isWellFormedDate(p[3])) continue;                // impossible date
            if (!parsePositiveInt(p[4], capacity)) continue;      // capacity must be >= 1
            events.add(new Event(p[1], p[2], p[3], capacity));
        } else if (p[0] == "BOOKING" && p.size() == 8) {
            // Fields: 0=BOOKING 1=bookingId 2=customerId 3=name 4=phone
            //         5=eventId 6=status 7=sequence
            RawBooking r;
            r.bookingId = p[1];
            r.customerId = p[2];
            r.customerName = p[3];
            r.phone = p[4];
            r.eventId = p[5];

            if (r.bookingId.empty() || r.customerId.empty() || r.customerName.empty()) continue;
            if (!isValidPhone(r.phone)) continue;
            if (findEvent(r.eventId) == nullptr) continue;        // booking of an unknown event

            // The status word must match exactly; a typo is skipped rather than
            // silently treated as Cancelled.
            if (p[6] == "Confirmed") r.status = BookingStatus::Confirmed;
            else if (p[6] == "Waiting") r.status = BookingStatus::Waiting;
            else if (p[6] == "Cancelled") r.status = BookingStatus::Cancelled;
            else continue;

            if (!parsePositiveInt(p[7], r.sequence)) continue;    // sequence must be >= 1
            records.add(r);   // valid; it will be applied in Phase 3
        }
        // Any other line (unknown tag, wrong number of fields, garbage) is ignored.
    }

    // ================= PHASE 2: creation order =================
    // Waiting lines may be out of order in a hand-edited file. Sort them so the
    // replay below sees them in the same order they were made.
    sortRawBookings(records);

    // ================= PHASE 3: replay in creation order =================
    // Rebuild confirmed counters, waiting queues, activeBookings and nextBookingNumber.
    for (int i = 0; i < records.size(); ++i) {
        const RawBooking& r = records[i];

        // (a) Duplicate booking ID: keep the first one. Check before insert,
        //     because HashMap::insert would refuse the duplicate silently but
        //     the side effects below would still run and double-count.
        if (bookings.contains(r.bookingId)) continue;

        Event* event = findEvent(r.eventId);            // non-null: checked in Phase 1
        string key = makeKey(r.customerId, r.eventId);  // "customerId|eventId"

        // (b) Never load more confirmed bookings than the event has seats.
        if (r.status == BookingStatus::Confirmed && event->isFull()) continue;

        // (c) One ACTIVE booking (Confirmed or Waiting) per customer per event.
        //     Cancelled records are passive, so they do not block a new booking.
        if (r.status != BookingStatus::Cancelled && activeBookings.contains(key))
            continue;

        // (d) Accepted: store the booking itself (Cancelled history included).
        Customer customer(r.customerId, r.customerName, r.phone);
        bookings.insert(r.bookingId, Booking(r.bookingId, customer, r.eventId, r.status, r.sequence));

        // (e) Update the derived structures according to the status.
        if (r.status == BookingStatus::Confirmed) {
            event->addConfirmed();
            activeBookings.insert(key, r.bookingId);
        } else if (r.status == BookingStatus::Waiting) {
            event->getWaitingList().enqueue(r.bookingId);   // FIFO: replay order = join order
            activeBookings.insert(key, r.bookingId);
        }
        // Cancelled: nothing else. Not counted, not queued, not active.

        // (f) The next generated ID must be larger than every sequence and every
        //     "B<number>" already in the file, otherwise an ID would be reused.
        if (r.sequence >= nextBookingNumber) nextBookingNumber = r.sequence + 1;
        int idNumber = bookingNumber(r.bookingId);
        if (idNumber >= nextBookingNumber) nextBookingNumber = idNumber + 1;
    }

    return true;
}
