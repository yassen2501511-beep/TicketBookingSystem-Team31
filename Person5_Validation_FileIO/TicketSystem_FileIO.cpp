// Person 5 - saving and loading the system
//
// File format (one line per record, fields separated by '|'):
//   EVENT|eventId|name|date|capacity
//   BOOKING|bookingId|customerId|name|phone|eventId|status|sequence
//
// Only events and bookings are saved. The rest is rebuilt on load:
// confirmed counts, waiting lists, activeBookings and nextBookingNumber.
#include "TicketSystem.h"
#include <cstdlib>   // atoi
#include <fstream>   // ifstream, ofstream
#include <string>

using namespace std;

namespace {

// '|' and newlines would break the file format, so replace them with spaces.
// Input checks already reject them; this is extra safety.
string toField(const string& value) {
    string clean = value;
    for (char& c : clean) {
        if (c == '|' || c == '\n' || c == '\r') c = ' ';
    }
    return clean;
}

// Same leap year rule as the validation file.
// Each .cpp has its own copy because this helper is private to the file.
bool isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

// Checks that a date is YYYY-MM-DD and a real calendar date.
// There is no "after today" check here: an old event is still valid data.
bool isWellFormedDate(const string& date) {
    if (date.size() != 10 || date[4] != '-' || date[7] != '-') return false;
    for (size_t i = 0; i < date.size(); ++i) {
        if (i != 4 && i != 7 && (date[i] < '0' || date[i] > '9')) return false;
    }

    int year = atoi(date.substr(0, 4).c_str());
    int month = atoi(date.substr(5, 2).c_str());
    int day = atoi(date.substr(8, 2).c_str());
    if (year < 1 || month < 1 || month > 12) return false;

    static const int days[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int maxDay = days[month - 1];
    if (month == 2 && isLeapYear(year)) maxDay = 29;
    return day >= 1 && day <= maxDay;
}

// Reads a positive number written with digits only ("10", "007").
// Returns false for "0", "-5", "3.5", "12a" or more than 9 digits.
// The value is written to out only when the function succeeds.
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

// "B7" -> 7. Anything else -> 0. Used only to keep nextBookingNumber ahead
// of the IDs that are already in the file.
int bookingNumber(const string& bookingId) {
    int value = 0;
    if (bookingId.size() < 2 || bookingId[0] != 'B' ||
        !parsePositiveInt(bookingId.substr(1), value)) return 0;
    return value;
}

// One checked BOOKING line, kept until the bookings can be applied in order.
struct RawBooking {
    string bookingId;
    string customerId;
    string customerName;
    string phone;
    string eventId;
    BookingStatus status = BookingStatus::Cancelled;
    int sequence = 0;
};

// Insertion sort by sequence. Stable: equal sequences keep their file order.
// The list is small, so O(n^2) is fine.
void sortRawBookings(DynamicArray<RawBooking>& list) {
    for (int i = 1; i < list.size(); ++i) {
        RawBooking current = list[i];
        int j = i - 1;
        while (j >= 0 && list[j].sequence > current.sequence) {
            list[j + 1] = list[j];
            --j;
        }
        list[j + 1] = current;
    }
}

} // namespace

// Splits a line at every '|' and adds the pieces to parts.
// "a|b|c" -> a, b, c. A line with N separators gives N+1 pieces.
void TicketSystem::splitLine(const string& line, DynamicArray<string>& parts) {
    string current;
    for (size_t i = 0; i < line.size(); ++i) {
        if (line[i] == '|') {
            parts.add(current);
            current = "";
        } else {
            current += line[i];
        }
    }
    parts.add(current);
}

// Saves all events and bookings to filename.
// Returns false if the file cannot be opened or a write fails.
bool TicketSystem::saveToFile(const string& filename) {
    ofstream out(filename.c_str(), ios::out | ios::binary | ios::trunc);
    if (!out) return false;

    // Events are already in creation order.
    for (int i = 0; i < events.size(); ++i) {
        Event* e = events[i];
        out << "EVENT|" << toField(e->getId()) << "|" << toField(e->getName()) << "|"
            << toField(e->getDate()) << "|" << e->getCapacity() << "\n";
    }

    // The hash map has no fixed order, so collect the bookings and sort them
    // by sequence. This keeps waiting lists in the same order after loading.
    DynamicArray<Booking*> all;
    bookings.collectValues(all);
    sortBySequence(all);
    for (int i = 0; i < all.size(); ++i) {
        const Booking* b = all[i];
        out << "BOOKING|" << toField(b->getBookingId()) << "|" << toField(b->getCustomer().getId()) << "|"
            << toField(b->getCustomer().getName()) << "|" << toField(b->getCustomer().getPhone()) << "|"
            << toField(b->getEventId()) << "|" << b->getStatusText() << "|" << b->getSequence() << "\n";
    }

    out.flush();
    return out.good();
}

// Loads the system from filename.
// Returns false only if the system is not empty or the file cannot be opened.
//
// Steps:
// 1. read every line, check it and keep the valid records
// 2. sort the booking records by sequence (creation order)
// 3. apply the bookings and rebuild the counters, queues and next ID
bool TicketSystem::loadFromFile(const string& filename) {
    if (events.size() > 0 || bookings.size() > 0) return false;

    ifstream in(filename.c_str(), ios::in | ios::binary);
    if (!in) return false;   // no file yet, start with an empty system

    DynamicArray<RawBooking> records;
    string line;

    // 1. Read and check.
    while (getline(in, line)) {
        DynamicArray<string> p;
        splitLine(line, p);
        for (int i = 0; i < p.size(); ++i) p[i] = trim(p[i]);   // also removes '\r'
        if (p[0].empty()) continue;   // blank line

        if (p[0] == "EVENT" && p.size() == 5) {
            int capacity = 0;
            if (p[1].empty() || p[2].empty()) continue;
            if (findEvent(p[1]) != nullptr) continue;          // duplicate event ID
            if (!isWellFormedDate(p[3])) continue;
            if (!parsePositiveInt(p[4], capacity)) continue;
            events.add(new Event(p[1], p[2], p[3], capacity));
        } else if (p[0] == "BOOKING" && p.size() == 8) {
            RawBooking r;
            r.bookingId = p[1];
            r.customerId = p[2];
            r.customerName = p[3];
            r.phone = p[4];
            r.eventId = p[5];

            if (r.bookingId.empty() || r.customerId.empty() || r.customerName.empty()) continue;
            if (!isValidPhone(r.phone)) continue;
            if (findEvent(r.eventId) == nullptr) continue;     // unknown event

            if (p[6] == "Confirmed") r.status = BookingStatus::Confirmed;
            else if (p[6] == "Waiting") r.status = BookingStatus::Waiting;
            else if (p[6] == "Cancelled") r.status = BookingStatus::Cancelled;
            else continue;                                     // unknown status

            if (!parsePositiveInt(p[7], r.sequence)) continue;
            records.add(r);
        }
        // Other lines are ignored.
    }

    // 2. Creation order.
    sortRawBookings(records);

    // 3. Apply the bookings.
    for (int i = 0; i < records.size(); ++i) {
        const RawBooking& r = records[i];

        // Duplicate ID: keep the first record. insert() would fail silently,
        // but the updates below would still run, so skip the whole line.
        if (bookings.contains(r.bookingId)) continue;

        Event* event = findEvent(r.eventId);
        string key = makeKey(r.customerId, r.eventId);

        // Do not load more confirmed bookings than the event can hold.
        if (r.status == BookingStatus::Confirmed && event->isFull()) continue;

        // One active booking per customer per event. Cancelled bookings do not count.
        if (r.status != BookingStatus::Cancelled && activeBookings.contains(key)) continue;

        Customer customer(r.customerId, r.customerName, r.phone);
        bookings.insert(r.bookingId, Booking(r.bookingId, customer, r.eventId, r.status, r.sequence));

        if (r.status == BookingStatus::Confirmed) {
            event->addConfirmed();
            activeBookings.insert(key, r.bookingId);
        } else if (r.status == BookingStatus::Waiting) {
            event->getWaitingList().enqueue(r.bookingId);
            activeBookings.insert(key, r.bookingId);
        }

        // Keep the next ID above every sequence and every B<number> in the file.
        if (r.sequence >= nextBookingNumber) nextBookingNumber = r.sequence + 1;
        int idNumber = bookingNumber(r.bookingId);
        if (idNumber >= nextBookingNumber) nextBookingNumber = idNumber + 1;
    }

    return true;
}
