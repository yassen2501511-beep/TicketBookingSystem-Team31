// Owner: Person 5
// Part of the TicketSystem class (its member functions are split over several .cpp files).
//
// This file contains persistence: saving the whole system to a text file and
// rebuilding every data structure from that file when the program starts again.
#include "TicketSystem.h"
#include <cstdlib>   // std::atoi
#include <fstream>   // std::ifstream / std::ofstream
#include <string>

namespace {

// Make sure a value cannot break the one-record-per-line, '|' separated format.
// ('|' and newlines are already rejected by the booking/event input checks;
// this is a second line of defence so the file can never be corrupted.)
std::string toField(const std::string& value) {
    std::string clean = value;
    for (std::size_t i = 0; i < clean.size(); ++i) {
        if (clean[i] == '|' || clean[i] == '\n' || clean[i] == '\r') clean[i] = ' ';
    }
    return clean;
}

// Files edited on Windows may end lines with "\r\n"; remove the '\r'.
void stripCarriageReturn(std::string& line) {
    while (!line.empty() && line[line.size() - 1] == '\r') line.pop_back();
}

bool isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

// The date must look like YYYY-MM-DD and be a real calendar date.
// Unlike isValidFutureDate, past dates ARE allowed here: an event that was
// saved in the past must still load correctly in the future.
bool isWellFormedDate(const std::string& date) {
    if (date.size() != 10 || date[4] != '-' || date[7] != '-') return false;
    for (std::size_t i = 0; i < date.size(); ++i) {
        if (i != 4 && i != 7 && (date[i] < '0' || date[i] > '9')) return false;
    }

    int year = std::atoi(date.substr(0, 4).c_str());
    int month = std::atoi(date.substr(5, 2).c_str());
    int day = std::atoi(date.substr(8, 2).c_str());
    if (year < 1 || month < 1 || month > 12) return false;

    static const int days[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int maxDay = days[month - 1];
    if (month == 2 && isLeapYear(year)) maxDay = 29;
    return day >= 1 && day <= maxDay;
}

// Read a positive whole number written with digits only (no sign, no spaces).
// Numbers are limited to 9 digits so they always fit in an int.
bool parsePositiveInt(const std::string& text, int& out) {
    if (text.empty() || text.size() > 9) return false;
    int value = 0;
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] < '0' || text[i] > '9') return false;
        value = value * 10 + (text[i] - '0');
    }
    if (value <= 0) return false;
    out = value;
    return true;
}

// Booking IDs are "B<number>" (B1, B2, ...). Return <number>, or 0 if the ID
// does not follow that pattern.
int bookingNumber(const std::string& bookingId) {
    if (bookingId.size() < 2 || bookingId[0] != 'B') return 0;
    int value = 0;
    for (std::size_t i = 1; i < bookingId.size(); ++i) {
        if (bookingId[i] < '0' || bookingId[i] > '9') return 0;
        if (value > 100000000) return 0;   // too large to be a generated ID
        value = value * 10 + (bookingId[i] - '0');
    }
    return value;
}

// A booking line that has been checked, waiting to be applied in creation order.
struct RawBooking {
    std::string bookingId;
    std::string customerId;
    std::string customerName;
    std::string phone;
    std::string eventId;
    BookingStatus status = BookingStatus::Cancelled;
    int sequence = 0;
};

// Insertion sort by sequence (creation order). Stable, so lines with the same
// sequence stay in file order. Lists are small, so O(n^2) is fine.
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

// Split a line at every '|' into parts.
void TicketSystem::splitLine(const std::string& line, DynamicArray<std::string>& parts) {
    std::string current;
    for (std::size_t i = 0; i < line.size(); ++i) {
        if (line[i] == '|') {
            parts.add(current);
            current = "";
        } else {
            current += line[i];
        }
    }
    parts.add(current);   // the last part
}

// File format (one record per line, fields separated by '|'):
//   EVENT|eventId|name|date|capacity
//   BOOKING|bookingId|customerId|name|phone|eventId|status|sequence
// Bookings are written in creation order (sequence), so the waiting queues can
// be rebuilt in the same FIFO order. The file is written in binary mode so it
// has the same '\n' line endings on every operating system.
bool TicketSystem::saveToFile(const std::string& filename) {
    std::ofstream out(filename.c_str(), std::ios::out | std::ios::binary | std::ios::trunc);
    if (!out) return false;

    for (int i = 0; i < events.size(); ++i) {
        Event* e = events[i];
        out << "EVENT|" << toField(e->getId()) << "|" << toField(e->getName()) << "|"
            << toField(e->getDate()) << "|" << e->getCapacity() << "\n";
    }

    // HashMap has no fixed order, so collect all bookings and sort by sequence.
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

// Rebuild the system from the file:
//   1. Read and validate every line. Bad/corrupt lines are skipped, never
//      allowed to crash the program or create half-valid records.
//   2. Sort valid booking lines by sequence (creation order).
//   3. Replay them in that order to rebuild:
//        - each Event's confirmed counter      (DynamicArray<Event*>)
//        - each Event's waiting queue  (FIFO)  (Queue<std::string>)
//        - bookings HashMap  : bookingId -> Booking
//        - activeBookings    : "customerId|eventId" -> bookingId
//        - nextBookingNumber : so new bookings never reuse an old ID
// Returns false if the file cannot be opened or the system is not empty.
bool TicketSystem::loadFromFile(const std::string& filename) {
    // Loading rebuilds the structures from zero, so it is only valid on an empty system.
    if (events.size() > 0 || bookings.size() > 0) return false;

    std::ifstream in(filename.c_str(), std::ios::in | std::ios::binary);
    if (!in) return false;   // no file yet: the program simply starts empty

    DynamicArray<RawBooking> records;
    std::string line;
    while (std::getline(in, line)) {
        stripCarriageReturn(line);
        DynamicArray<std::string> p;
        splitLine(line, p);
        for (int i = 0; i < p.size(); ++i) p[i] = trim(p[i]);
        if (p[0].empty()) continue;   // blank line

        // ---- EVENT record ----
        if (p[0] == "EVENT" && p.size() == 5) {
            int capacity = 0;
            if (p[1].empty() || p[2].empty()) continue;           // missing ID or name
            if (findEvent(p[1]) != nullptr) continue;             // duplicate event ID
            if (!isWellFormedDate(p[3])) continue;                // impossible date
            if (!parsePositiveInt(p[4], capacity)) continue;      // capacity must be >= 1
            events.add(new Event(p[1], p[2], p[3], capacity));
        }
        // ---- BOOKING record ----
        else if (p[0] == "BOOKING" && p.size() == 8) {
            RawBooking r;
            r.bookingId = p[1];
            r.customerId = p[2];
            r.customerName = p[3];
            r.phone = p[4];
            r.eventId = p[5];

            if (r.bookingId.empty() || r.customerId.empty() || r.customerName.empty()) continue;
            if (!isValidPhone(r.phone)) continue;
            if (findEvent(r.eventId) == nullptr) continue;        // booking of an unknown event

            if (p[6] == "Confirmed") r.status = BookingStatus::Confirmed;
            else if (p[6] == "Waiting") r.status = BookingStatus::Waiting;
            else if (p[6] == "Cancelled") r.status = BookingStatus::Cancelled;
            else continue;                                        // unknown status text

            if (!parsePositiveInt(p[7], r.sequence)) continue;    // sequence must be >= 1
            records.add(r);
        }
        // Any other line (unknown tag, wrong number of fields, garbage) is ignored.
    }

    // Replay the bookings in creation order, whatever order they were written in.
    sortRawBookings(records);
    for (int i = 0; i < records.size(); ++i) {
        const RawBooking& r = records[i];
        if (bookings.contains(r.bookingId)) continue;   // duplicate booking ID: skip the whole line

        Event* event = findEvent(r.eventId);
        std::string key = makeKey(r.customerId, r.eventId);

        if (r.status == BookingStatus::Confirmed && event->isFull()) continue;  // never exceed capacity
        if (r.status != BookingStatus::Cancelled && activeBookings.contains(key))
            continue;   // a customer can only have one active booking per event

        // The record is accepted: store it and update the derived bookkeeping.
        Customer customer(r.customerId, r.customerName, r.phone);
        bookings.insert(r.bookingId, Booking(r.bookingId, customer, r.eventId, r.status, r.sequence));

        if (r.status == BookingStatus::Confirmed) {
            event->addConfirmed();
            activeBookings.insert(key, r.bookingId);
        } else if (r.status == BookingStatus::Waiting) {
            event->getWaitingList().enqueue(r.bookingId);
            activeBookings.insert(key, r.bookingId);
        }

        // The next generated booking ID must be larger than every ID/sequence
        // that already exists in the file, otherwise IDs would be reused.
        if (r.sequence >= nextBookingNumber) nextBookingNumber = r.sequence + 1;
        int idNumber = bookingNumber(r.bookingId);
        if (idNumber >= nextBookingNumber) nextBookingNumber = idNumber + 1;
    }
    return true;
}
