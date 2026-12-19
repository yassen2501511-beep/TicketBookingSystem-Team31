// Tests for Person 5's part: validation + file I/O.
//
// The tests use only the public TicketSystem interface (no GUI, no Qt), so they
// exercise exactly what the real application calls:
//   - date validation        through TicketSystem::addEvent
//   - phone validation/trim  through TicketSystem::bookTicket
//   - saving/loading         through TicketSystem::saveToFile / loadFromFile
//
// Build with CMake (see README) or directly:
//   g++ -std=c++17 -I<all folders> tests/test_part5.cpp <core .cpp files> -o test_part5
#include "TicketSystem.h"

#include <cstdio>
#include <ctime>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

// ---------------------------------------------------------------------------
// Tiny test helpers
// ---------------------------------------------------------------------------
static int g_checks = 0;
static int g_failures = 0;

static void check(bool ok, const std::string& what, int line) {
    ++g_checks;
    if (!ok) {
        ++g_failures;
        std::cout << "    FAIL line " << line << ": " << what << "\n";
    }
}

template <typename A, typename B>
static void checkEq(const A& actual, const B& expected, const std::string& what, int line) {
    ++g_checks;
    if (!(actual == expected)) {
        ++g_failures;
        std::cout << "    FAIL line " << line << ": " << what
                  << "  (got '" << actual << "', expected '" << expected << "')\n";
    }
}

#define CHECK(cond) check((cond), #cond, __LINE__)
#define CHECK_EQ(actual, expected) checkEq((actual), (expected), #actual " == " #expected, __LINE__)

static bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

// ---------------------------------------------------------------------------
// Date / file helpers
// ---------------------------------------------------------------------------
static std::tm localNow() {
    std::time_t now = std::time(nullptr);
    std::tm t;
#ifdef _MSC_VER
    localtime_s(&t, &now);
#else
    t = *std::localtime(&now);
#endif
    return t;
}

// Today's local date + offsetDays, formatted as YYYY-MM-DD.
static std::string dateOffset(int offsetDays) {
    std::tm t = localNow();
    t.tm_hour = 12;
    t.tm_min = 0;
    t.tm_sec = 0;
    t.tm_mday += offsetDays;
    std::mktime(&t);   // normalises the date (handles month/year boundaries)
    char buffer[16];
    std::snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d",
                  t.tm_year + 1900, t.tm_mon + 1, t.tm_mday);
    return buffer;
}

static bool isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

// A February 29th that is definitely in the future (a leap year after this one).
static std::string futureLeapDay() {
    int year = localNow().tm_year + 1900 + 1;
    while (!isLeapYear(year)) ++year;
    return std::to_string(year) + "-02-29";
}

// A year in the future that is NOT a leap year.
static std::string futureNonLeapYear() {
    int year = localNow().tm_year + 1900 + 1;
    while (isLeapYear(year)) ++year;
    return std::to_string(year);
}

static void writeFile(const std::string& path, const std::string& content) {
    std::ofstream out(path.c_str(), std::ios::out | std::ios::binary | std::ios::trunc);
    out << content;
}

static std::string readFile(const std::string& path) {
    std::ifstream in(path.c_str(), std::ios::in | std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

static std::vector<std::string> splitLines(const std::string& content) {
    std::vector<std::string> lines;
    std::istringstream in(content);
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line[line.size() - 1] == '\r') line.pop_back();
        lines.push_back(line);
    }
    return lines;
}

static bool fileExists(const std::string& path) {
    std::ifstream in(path.c_str());
    return in.good();
}

// ---------------------------------------------------------------------------
// Helpers that inspect the system through its public interface
// ---------------------------------------------------------------------------
static Event* eventById(TicketSystem& sys, const std::string& eventId) {
    for (int i = 0; i < sys.getEventCount(); ++i) {
        if (sys.getEventAt(i)->getId() == eventId) return sys.getEventAt(i);
    }
    return nullptr;
}

// "confirmed/remaining/waiting" for an event, or "missing".
static std::string eventSummary(TicketSystem& sys, const std::string& eventId) {
    Event* e = eventById(sys, eventId);
    if (e == nullptr) return "missing";
    return std::to_string(e->getConfirmedCount()) + "/" +
           std::to_string(e->getRemainingCapacity()) + "/" +
           std::to_string(e->getWaitingList().size());
}

static std::string joinBookingIds(const DynamicArray<Booking*>& list) {
    std::string out;
    for (int i = 0; i < list.size(); ++i) {
        if (i > 0) out += ",";
        out += list[i]->getBookingId();
    }
    return out;
}

static std::string confirmedIds(TicketSystem& sys, const std::string& eventId) {
    DynamicArray<Booking*> list;
    sys.getConfirmedBookings(eventId, list);
    return joinBookingIds(list);
}

static std::string waitingIds(TicketSystem& sys, const std::string& eventId) {
    DynamicArray<Booking*> list;
    sys.getWaitingList(eventId, list);
    return joinBookingIds(list);
}

static std::string statusOf(TicketSystem& sys, const std::string& bookingId) {
    const Booking* b = sys.searchByBookingId(bookingId);
    return b == nullptr ? "<missing>" : b->getStatusText();
}

// ===========================================================================
// 1. Date validation (used by addEvent) and trimming of event fields
// ===========================================================================
static void testDateValidation() {
    std::cout << "  testDateValidation\n";
    TicketSystem sys;
    const std::string nonLeap = futureNonLeapYear();

    std::vector<std::string> badDates = {
        "2027-1-05",              // day not two digits
        "2027-01-5",              // day not two digits
        "05-01-2027",             // DD-MM-YYYY
        "2027/01/05",             // wrong separators
        "2027-01-05extra",        // trailing characters
        "abcd-ef-gh",             // letters
        "2027-13-01",             // month 13
        "2027-00-10",             // month 00
        "2027-04-31",             // April has 30 days
        "2027-02-00",             // day 00
        "2027-02-32",             // impossible day
        nonLeap + "-02-29",       // Feb 29 in a non-leap year
        dateOffset(0),            // today is not "future"
        dateOffset(-1)            // yesterday
    };

    for (std::size_t i = 0; i < badDates.size(); ++i) {
        OperationResult r = sys.addEvent("BAD" + std::to_string(i), "Bad Event", badDates[i], 5);
        CHECK(!r.success);
        CHECK(!r.message.empty());
        CHECK_EQ(r.message.substr(0, 12), std::string("Invalid date"));
        CHECK_EQ(sys.getEventCount(), 0);   // a rejected event is never stored
    }

    // Empty / blank fields are rejected too.
    CHECK(!sys.addEvent("E0", "Empty Date", "", 5).success);
    CHECK(!sys.addEvent("E0", "Blank Date", "    ", 5).success);

    // Tomorrow is valid; surrounding spaces/tabs/newlines are trimmed.
    const std::string tomorrow = dateOffset(1);
    OperationResult ok = sys.addEvent("  E1\t", "  Jazz Night  ", "  " + tomorrow + "\r\n", 10);
    CHECK(ok.success);
    CHECK_EQ(sys.getEventCount(), 1);
    Event* e1 = eventById(sys, "E1");
    CHECK(e1 != nullptr);
    if (e1 != nullptr) {
        CHECK_EQ(e1->getId(), std::string("E1"));
        CHECK_EQ(e1->getName(), std::string("Jazz Night"));
        CHECK_EQ(e1->getDate(), tomorrow);
        CHECK_EQ(e1->getCapacity(), 10);
    }

    // A real future leap day is accepted.
    const std::string leapDay = futureLeapDay();
    CHECK(sys.addEvent("E2", "Leap Day", leapDay, 3).success);
    CHECK_EQ(sys.getEventCount(), 2);

    // Duplicate ID is rejected (other part's rule, still good to confirm here).
    CHECK(!sys.addEvent("E1", "Duplicate", tomorrow, 4).success);

    // Capacity must be positive.
    CHECK(!sys.addEvent("E3", "Zero Capacity", tomorrow, 0).success);
    CHECK(!sys.addEvent("E3", "Negative Capacity", tomorrow, -3).success);
    CHECK_EQ(sys.getEventCount(), 2);
}

// ===========================================================================
// 2. Phone validation (used by bookTicket) and trimming of input
// ===========================================================================
static void testPhoneValidation() {
    std::cout << "  testPhoneValidation\n";
    TicketSystem sys;
    CHECK(sys.addEvent("E1", "Concert", dateOffset(5), 20).success);

    struct ValidCase { std::string input; std::string stored; };
    std::vector<ValidCase> valid = {
        {"01012345678", "01012345678"},
        {"+20 100 123 4567", "+20 100 123 4567"},
        {"123-456-7890", "123-456-7890"},
        {"1234567", "1234567"},                       // exactly 7 digits
        {"+123456789012345", "+123456789012345"},     // exactly 15 digits
        {"  0100 123 4567  ", "0100 123 4567"}        // trimmed at both ends
    };

    for (std::size_t i = 0; i < valid.size(); ++i) {
        const std::string cid = "C" + std::to_string(i + 1);
        OperationResult r = sys.bookTicket("E1", cid, "Customer " + std::to_string(i + 1), valid[i].input);
        CHECK(r.success);
        const std::string expectedId = "B" + std::to_string(i + 1);
        CHECK(contains(r.message, expectedId));
        const Booking* b = sys.searchByBookingId(expectedId);
        CHECK(b != nullptr);
        if (b != nullptr) {
            CHECK_EQ(b->getCustomer().getPhone(), valid[i].stored);
            CHECK_EQ(b->getStatusText(), std::string("Confirmed"));
        }
    }

    std::vector<std::string> invalid = {
        "",                            // empty
        "123456",                      // only 6 digits
        "1234567890123456",            // 16 digits
        "+1234567890123456",           // 16 digits with '+'
        "010ABC4567",                  // letters
        "++201001234567",              // '+' not only at the start
        "0100+1234567",                // '+' in the middle
        "0100\t1234567",               // tab inside
        "-------",                     // no digits
        "123 456 789 012 345 678",     // 18 digits
        "0100 1234 5678 9012 3456 789" // too long
    };

    for (std::size_t i = 0; i < invalid.size(); ++i) {
        OperationResult r = sys.bookTicket("E1", "BAD" + std::to_string(i), "Bad Phone", invalid[i]);
        CHECK(!r.success);
        CHECK(!r.message.empty());
        DynamicArray<Booking*> found;
        sys.searchByCustomerId("BAD" + std::to_string(i), found);
        CHECK_EQ(found.size(), 0);     // nothing was stored for a rejected booking
    }

    // Rejected attempts did not use up booking IDs: the next booking is B7.
    OperationResult r = sys.bookTicket("E1", "C99", "Valid Again", "999999999");
    CHECK(r.success);
    CHECK(contains(r.message, "B7"));
    CHECK(sys.searchByBookingId("B7") != nullptr);
    CHECK(sys.searchByBookingId("B8") == nullptr);
    CHECK_EQ(confirmedIds(sys, "E1"),
             std::string("B1,B2,B3,B4,B5,B6,B7"));
}

// ===========================================================================
// 3. Save -> load round trip, rebuilding every data structure
// ===========================================================================
static void testRoundTrip() {
    std::cout << "  testRoundTrip\n";
    const std::string file1 = "part5_roundtrip_1.tmp";
    const std::string file2 = "part5_roundtrip_2.tmp";
    std::remove(file1.c_str());
    std::remove(file2.c_str());

    const std::string d1 = dateOffset(10);
    const std::string d2 = dateOffset(20);
    const std::string d3 = dateOffset(30);

    {
        TicketSystem sys;
        CHECK(sys.addEvent("E1", "Jazz Night", d1, 2).success);
        CHECK(sys.addEvent("E2", "AI Summit", d2, 1).success);
        CHECK(sys.addEvent("E3", "Open Day", d3, 5).success);

        OperationResult r;

        // B1, B2 confirmed; B3, B4 join the waiting list of E1.
        r = sys.bookTicket("E1", "C1", "Ali Hassan", "01000000001");
        CHECK(r.success); CHECK(contains(r.message, "B1")); CHECK_EQ(statusOf(sys, "B1"), std::string("Confirmed"));
        r = sys.bookTicket("E1", "C2", "Sara Mostafa", "01000000002");
        CHECK(r.success); CHECK(contains(r.message, "B2")); CHECK_EQ(statusOf(sys, "B2"), std::string("Confirmed"));
        r = sys.bookTicket("E1", "C3", "Omar Tarek", "01000000003");
        CHECK(r.success); CHECK(contains(r.message, "B3")); CHECK(contains(r.message, "waiting list"));
        r = sys.bookTicket("E1", "C4", "Mona Samir", "01000000004");
        CHECK(r.success); CHECK(contains(r.message, "B4")); CHECK(contains(r.message, "waiting list"));

        // B5 takes the only ticket of E2.
        r = sys.bookTicket("E2", "C5", "Youssef Adel", "01000000005");
        CHECK(r.success); CHECK(contains(r.message, "B5")); CHECK_EQ(statusOf(sys, "B5"), std::string("Confirmed"));

        // C1 cancels -> B3 (first in line) is promoted automatically.
        r = sys.cancelConfirmedBooking("E1", "C1");
        CHECK(r.success); CHECK(contains(r.message, "B3")); CHECK(contains(r.message, "CONFIRMED"));

        // C4 cancels the waiting request -> removed from the middle of the queue.
        r = sys.cancelWaitingRequest("E1", "C4");
        CHECK(r.success);

        // B6 waits for E2; B7 and B8 wait for E1; B9 is confirmed for E3.
        r = sys.bookTicket("E2", "C6", "Hana Nabil", "01000000006");
        CHECK(r.success); CHECK(contains(r.message, "B6")); CHECK(contains(r.message, "waiting list"));
        r = sys.bookTicket("E1", "C7", "Karim Fathy", "01000000007");
        CHECK(r.success); CHECK(contains(r.message, "B7")); CHECK(contains(r.message, "waiting list"));
        r = sys.bookTicket("E1", "C8", "Laila Ibrahim", "01000000008");
        CHECK(r.success); CHECK(contains(r.message, "B8")); CHECK(contains(r.message, "waiting list"));
        r = sys.bookTicket("E3", "C9", "Noor Hany", "01000000009");
        CHECK(r.success); CHECK(contains(r.message, "B9")); CHECK_EQ(statusOf(sys, "B9"), std::string("Confirmed"));

        // State before saving:
        //   E1: B2, B3 confirmed; B7, B8 waiting
        //   E2: B5 confirmed; B6 waiting
        //   E3: B9 confirmed
        //   history: B1 Cancelled, B4 Cancelled
        CHECK_EQ(eventSummary(sys, "E1"), std::string("2/0/2"));
        CHECK_EQ(eventSummary(sys, "E2"), std::string("1/0/1"));
        CHECK_EQ(eventSummary(sys, "E3"), std::string("1/4/0"));
        CHECK_EQ(confirmedIds(sys, "E1"), std::string("B2,B3"));
        CHECK_EQ(waitingIds(sys, "E1"), std::string("B7,B8"));

        CHECK(sys.saveToFile(file1));
    }

    // ---- Check the file format ----
    const std::string content = readFile(file1);
    CHECK(!content.empty());
    CHECK(!contains(content, "\r"));   // always '\n' line endings
    std::vector<std::string> lines = splitLines(content);
    CHECK_EQ(lines.size(), static_cast<std::size_t>(12));   // 3 events + 9 bookings
    if (lines.size() == 12) {
        CHECK_EQ(lines[0], "EVENT|E1|Jazz Night|" + d1 + "|2");
        CHECK_EQ(lines[1], "EVENT|E2|AI Summit|" + d2 + "|1");
        CHECK_EQ(lines[2], "EVENT|E3|Open Day|" + d3 + "|5");
        // Bookings are written in creation order B1..B9, including cancelled ones.
        for (int i = 0; i < 9; ++i) {
            const std::string prefix = "BOOKING|B" + std::to_string(i + 1) + "|";
            CHECK_EQ(lines[3 + i].substr(0, prefix.size()), prefix);
        }
        CHECK_EQ(lines[3 + 2], std::string("BOOKING|B3|C3|Omar Tarek|01000000003|E1|Confirmed|3"));
        CHECK_EQ(lines[3 + 3], std::string("BOOKING|B4|C4|Mona Samir|01000000004|E1|Cancelled|4"));
        CHECK_EQ(lines[3 + 7], std::string("BOOKING|B8|C8|Laila Ibrahim|01000000008|E1|Waiting|8"));
    }

    // ---- Load into a brand-new system ----
    TicketSystem loaded;
    CHECK(loaded.loadFromFile(file1));
    CHECK_EQ(loaded.getEventCount(), 3);

    Event* e1 = eventById(loaded, "E1");
    Event* e2 = eventById(loaded, "E2");
    Event* e3 = eventById(loaded, "E3");
    CHECK(e1 != nullptr); CHECK(e2 != nullptr); CHECK(e3 != nullptr);
    if (e1 != nullptr && e2 != nullptr && e3 != nullptr) {
        CHECK_EQ(e1->getName(), std::string("Jazz Night"));
        CHECK_EQ(e1->getDate(), d1);
        CHECK_EQ(e1->getCapacity(), 2);
        CHECK_EQ(e2->getName(), std::string("AI Summit"));
        CHECK_EQ(e2->getDate(), d2);
        CHECK_EQ(e2->getCapacity(), 1);
        CHECK_EQ(e3->getName(), std::string("Open Day"));
        CHECK_EQ(e3->getDate(), d3);
        CHECK_EQ(e3->getCapacity(), 5);
    }

    // Counters rebuilt.
    CHECK_EQ(eventSummary(loaded, "E1"), std::string("2/0/2"));
    CHECK_EQ(eventSummary(loaded, "E2"), std::string("1/0/1"));
    CHECK_EQ(eventSummary(loaded, "E3"), std::string("1/4/0"));

    // Confirmed tables and FIFO waiting queues rebuilt in the right order.
    CHECK_EQ(confirmedIds(loaded, "E1"), std::string("B2,B3"));
    CHECK_EQ(waitingIds(loaded, "E1"), std::string("B7,B8"));
    CHECK_EQ(confirmedIds(loaded, "E2"), std::string("B5"));
    CHECK_EQ(waitingIds(loaded, "E2"), std::string("B6"));
    CHECK_EQ(confirmedIds(loaded, "E3"), std::string("B9"));

    // Waiting queue details (FIFO order and customer data).
    DynamicArray<Booking*> waiting;
    loaded.getWaitingList("E1", waiting);
    CHECK_EQ(waiting.size(), 2);
    if (waiting.size() == 2) {
        CHECK_EQ(waiting[0]->getBookingId(), std::string("B7"));
        CHECK_EQ(waiting[0]->getCustomer().getName(), std::string("Karim Fathy"));
        CHECK_EQ(waiting[0]->getCustomer().getPhone(), std::string("01000000007"));
        CHECK_EQ(waiting[0]->getStatusText(), std::string("Waiting"));
        CHECK_EQ(waiting[1]->getBookingId(), std::string("B8"));
        CHECK_EQ(waiting[1]->getCustomer().getId(), std::string("C8"));
    }

    // Every booking (including cancelled history) is searchable with the right status.
    const std::string expectedStatus[9] = {
        "Cancelled", "Confirmed", "Confirmed", "Cancelled", "Confirmed",
        "Waiting", "Waiting", "Waiting", "Confirmed"
    };
    for (int i = 0; i < 9; ++i) {
        CHECK_EQ(statusOf(loaded, "B" + std::to_string(i + 1)), expectedStatus[i]);
    }
    const Booking* b5 = loaded.searchByBookingId("B5");
    CHECK(b5 != nullptr);
    if (b5 != nullptr) {
        CHECK_EQ(b5->getEventId(), std::string("E2"));
        CHECK_EQ(b5->getCustomer().getName(), std::string("Youssef Adel"));
        CHECK_EQ(b5->getCustomer().getPhone(), std::string("01000000005"));
        CHECK_EQ(b5->getSequence(), 5);
    }
    // searchByBookingId trims the value (trim is in Part 5).
    CHECK(loaded.searchByBookingId("  B3  ") != nullptr);

    // Search by customer ID works after loading.
    DynamicArray<Booking*> byCustomer;
    loaded.searchByCustomerId("C1", byCustomer);
    CHECK_EQ(joinBookingIds(byCustomer), std::string("B1"));
    byCustomer.clear();
    loaded.searchByCustomerId("C8", byCustomer);
    CHECK_EQ(joinBookingIds(byCustomer), std::string("B8"));
    byCustomer.clear();
    loaded.searchByCustomerId("NOBODY", byCustomer);
    CHECK_EQ(byCustomer.size(), 0);

    // Saving the loaded state again gives exactly the same file.
    TicketSystem loaded2;
    CHECK(loaded2.loadFromFile(file1));
    CHECK(loaded2.saveToFile(file2));
    CHECK_EQ(readFile(file2), content);

    // Loading on a system that already has data is refused and changes nothing.
    CHECK(!loaded.loadFromFile(file1));
    CHECK_EQ(loaded.getEventCount(), 3);

    // ---- Keep working after loading: IDs continue and promotion still works ----
    OperationResult r = loaded.bookTicket("E1", "C10", "New Waiting", "01000000010");
    CHECK(r.success);
    CHECK(contains(r.message, "B10"));          // next ID continues after B9
    CHECK(contains(r.message, "waiting list"));
    CHECK_EQ(waitingIds(loaded, "E1"), std::string("B7,B8,B10"));

    r = loaded.bookTicket("E3", "C11", "New Confirmed", "01000000011");
    CHECK(r.success);
    CHECK(contains(r.message, "B11"));
    CHECK_EQ(statusOf(loaded, "B11"), std::string("Confirmed"));

    // Cancel B2 -> first waiting customer (B7) is promoted; B8 stays first in line.
    r = loaded.cancelConfirmedBooking("E1", "C2");
    CHECK(r.success);
    CHECK(contains(r.message, "B7"));
    CHECK_EQ(confirmedIds(loaded, "E1"), std::string("B3,B7"));
    CHECK_EQ(waitingIds(loaded, "E1"), std::string("B8,B10"));
    CHECK_EQ(statusOf(loaded, "B2"), std::string("Cancelled"));
    CHECK_EQ(statusOf(loaded, "B7"), std::string("Confirmed"));

    // Cancel B5 -> B6 (waiting for E2) is promoted.
    r = loaded.cancelConfirmedBooking("E2", "C5");
    CHECK(r.success);
    CHECK(contains(r.message, "B6"));
    CHECK_EQ(confirmedIds(loaded, "E2"), std::string("B6"));
    CHECK_EQ(waitingIds(loaded, "E2"), std::string(""));

    // B8 gives up -> waiting list of E1 is just B10.
    r = loaded.cancelWaitingRequest("E1", "C8");
    CHECK(r.success);
    CHECK_EQ(waitingIds(loaded, "E1"), std::string("B10"));
    CHECK_EQ(statusOf(loaded, "B8"), std::string("Cancelled"));

    // Save the changed system and load it once more.
    CHECK(loaded.saveToFile(file2));
    TicketSystem loaded3;
    CHECK(loaded3.loadFromFile(file2));
    CHECK_EQ(eventSummary(loaded3, "E1"), std::string("2/0/1"));
    CHECK_EQ(eventSummary(loaded3, "E2"), std::string("1/0/0"));
    CHECK_EQ(eventSummary(loaded3, "E3"), std::string("2/3/0"));
    CHECK_EQ(confirmedIds(loaded3, "E1"), std::string("B3,B7"));
    CHECK_EQ(waitingIds(loaded3, "E1"), std::string("B10"));
    CHECK_EQ(confirmedIds(loaded3, "E3"), std::string("B9,B11"));
    CHECK_EQ(statusOf(loaded3, "B8"), std::string("Cancelled"));

    std::remove(file1.c_str());
    std::remove(file2.c_str());
}

// ===========================================================================
// 4. Missing / empty files, unwritable path
// ===========================================================================
static void testFileBasics() {
    std::cout << "  testFileBasics\n";
    const std::string missing = "part5_does_not_exist.tmp";
    const std::string empty = "part5_empty.tmp";
    std::remove(missing.c_str());
    std::remove(empty.c_str());

    TicketSystem sys;
    // First run: there is no data file yet.
    CHECK(!sys.loadFromFile(missing));
    CHECK_EQ(sys.getEventCount(), 0);

    // Saving an empty system produces an empty file that loads without errors.
    CHECK(sys.saveToFile(empty));
    CHECK(fileExists(empty));
    CHECK_EQ(readFile(empty), std::string(""));
    TicketSystem loaded;
    CHECK(loaded.loadFromFile(empty));
    CHECK_EQ(loaded.getEventCount(), 0);

    // A path that cannot be opened reports failure instead of crashing.
    CHECK(!sys.saveToFile("part5_no_such_folder_xyz/ticket_data.txt"));

    std::remove(empty.c_str());
}

// ===========================================================================
// 5. Corrupt / hand-edited data file: bad lines are skipped, good ones load
// ===========================================================================
static void testLoaderRobustness() {
    std::cout << "  testLoaderRobustness\n";
    const std::string file = "part5_corrupt.tmp";
    const std::string onlyBad = "part5_only_bad.tmp";
    const std::string file2 = "part5_corrupt_resaved.tmp";

    std::ostringstream f;
    f << "\r\n";                                                        // blank line: ignore
    f << "this is not a valid line\r\n";                                // garbage: ignore
    f << "FOO|bar|baz\r\n";                                             // unknown tag: ignore
    f << "EVENT|E1|Valid Event|2028-06-15|2\r\n";                       // OK
    f << "EVENT|E1|Duplicate Event|2028-06-16|5\r\n";                   // duplicate ID: skip
    f << "EVENT|E2|Zero Capacity|2028-06-15|0\r\n";                     // capacity 0: skip
    f << "EVENT|E3|Text Capacity|2028-06-15|abc\r\n";                   // capacity not a number: skip
    f << "EVENT|E4|Missing Field|2028-06-15\r\n";                       // only 4 fields: skip
    f << "EVENT||No Id|2028-06-15|3\r\n";                               // empty ID: skip
    f << "EVENT|E5|Impossible Date|2028-02-30|3\r\n";                   // Feb 30: skip
    f << "EVENT|E6|Wrong Date Format|15-06-2028|3\r\n";                 // wrong format: skip
    f << "EVENT|E7|Past Event|2020-01-01|5\r\n";                        // OK (past dates allowed)
    f << "EVENT|E8|Second Valid|2028-07-01|1\r\n";                      // OK
    // Booking lines are deliberately not in creation order: B4 (seq 4) comes first.
    f << "BOOKING|B4|C4|Mona|01000000004|E1|Waiting|4\r\n";             // OK (waiting)
    f << "BOOKING|B1|C1|Ali|01000000001|E1|Confirmed|1\r\n";            // OK
    f << "BOOKING|B2|C2|Sara|01000000002|E1|Confirmed|2\r\n";           // OK (E1 now full)
    f << "BOOKING|B3|C3|Omar|01000000003|E1|Confirmed|3\r\n";           // E1 full: skip
    f << "BOOKING|B1|C5|Dup Id|01000000005|E8|Waiting|5\r\n";           // duplicate booking ID: skip
    f << "BOOKING|B6|C6|Nour|01000000006|E99|Confirmed|6\r\n";          // unknown event: skip
    f << "BOOKING|B7|C7|Hany|01000000007|E8|Maybe|7\r\n";               // unknown status: skip
    f << "BOOKING|B8|C8|Bad Phone|12345|E8|Confirmed|8\r\n";            // invalid phone: skip
    f << "BOOKING|B9|C9|Bad Seq|01000000009|E8|Confirmed|abc\r\n";      // bad sequence: skip
    f << "BOOKING|B10|C2|Sara Again|01000000010|E1|Waiting|10\r\n";     // C2 already active on E1: skip
    f << "BOOKING|B11|C11|Zero Seq|01000000011|E8|Confirmed|0\r\n";     // sequence 0: skip
    f << "BOOKING||C12|No Id|01000000012|E8|Confirmed|12\r\n";          // empty booking ID: skip
    f << "BOOKING|B13|C13|Valid Confirm|01000000013|E8|Confirmed|13\r\n";       // OK (fills E8)
    f << "BOOKING|B14|C14|New Customer|+20 100 555 7777|E8|Waiting|14\r\n";    // OK (waiting)
    f << "BOOKING|BAD|C15|Odd Id|01000000015|E1|Waiting|15\r\n";        // OK (ID is not B<number>)
    f << "BOOKING|B20|C16|Cancelled History|01000000016|E1|Cancelled|16\r\n";  // OK (cancelled)
    f << "BOOKING|B21|C17|Short Line|01000000017|E1|Waiting\r\n";       // wrong field count: skip
    writeFile(file, f.str());

    TicketSystem sys;
    CHECK(sys.loadFromFile(file));

    // Only the three valid events were loaded.
    CHECK_EQ(sys.getEventCount(), 3);
    CHECK(eventById(sys, "E1") != nullptr);
    CHECK(eventById(sys, "E2") == nullptr);
    CHECK(eventById(sys, "E3") == nullptr);
    CHECK(eventById(sys, "E4") == nullptr);
    CHECK(eventById(sys, "E5") == nullptr);
    CHECK(eventById(sys, "E6") == nullptr);
    CHECK(eventById(sys, "E7") != nullptr);
    CHECK(eventById(sys, "E8") != nullptr);
    Event* e1 = eventById(sys, "E1");
    Event* e7 = eventById(sys, "E7");
    Event* e8 = eventById(sys, "E8");
    if (e1 != nullptr) CHECK_EQ(e1->getName(), std::string("Valid Event"));   // duplicate did not overwrite
    if (e7 != nullptr) CHECK_EQ(e7->getDate(), std::string("2020-01-01"));
    if (e8 != nullptr) CHECK_EQ(e8->getCapacity(), 1);

    // Rebuilt bookkeeping:
    //   E1: B1, B2 confirmed; B4, BAD waiting (in creation order)
    //   E8: B13 confirmed; B14 waiting
    CHECK_EQ(eventSummary(sys, "E1"), std::string("2/0/2"));
    CHECK_EQ(eventSummary(sys, "E7"), std::string("0/5/0"));
    CHECK_EQ(eventSummary(sys, "E8"), std::string("1/0/1"));
    CHECK_EQ(confirmedIds(sys, "E1"), std::string("B1,B2"));
    CHECK_EQ(waitingIds(sys, "E1"), std::string("B4,BAD"));
    CHECK_EQ(confirmedIds(sys, "E8"), std::string("B13"));
    CHECK_EQ(waitingIds(sys, "E8"), std::string("B14"));

    // Accepted bookings exist; rejected lines are completely absent.
    CHECK_EQ(statusOf(sys, "B1"), std::string("Confirmed"));
    CHECK_EQ(statusOf(sys, "B2"), std::string("Confirmed"));
    CHECK_EQ(statusOf(sys, "B4"), std::string("Waiting"));
    CHECK_EQ(statusOf(sys, "B13"), std::string("Confirmed"));
    CHECK_EQ(statusOf(sys, "B14"), std::string("Waiting"));
    CHECK_EQ(statusOf(sys, "BAD"), std::string("Waiting"));
    CHECK_EQ(statusOf(sys, "B20"), std::string("Cancelled"));

    const char* skipped[] = {"B3", "B5", "B6", "B7", "B8", "B9", "B10", "B11", "B12", "B21"};
    for (std::size_t i = 0; i < sizeof(skipped) / sizeof(skipped[0]); ++i) {
        CHECK(sys.searchByBookingId(skipped[i]) == nullptr);
    }

    // The duplicate B1 line did not overwrite the first B1.
    const Booking* b1 = sys.searchByBookingId("B1");
    CHECK(b1 != nullptr);
    if (b1 != nullptr) {
        CHECK_EQ(b1->getCustomer().getId(), std::string("C1"));
        CHECK_EQ(b1->getCustomer().getName(), std::string("Ali"));
    }
    // A customer whose second line was rejected only has the accepted booking.
    DynamicArray<Booking*> c2;
    sys.searchByCustomerId("C2", c2);
    CHECK_EQ(joinBookingIds(c2), std::string("B2"));

    // New booking IDs must not collide with anything loaded from the file:
    // highest sequence was 16 and highest "B<number>" was B20 -> next is B21.
    OperationResult r = sys.bookTicket("E7", "C50", "New Person", "01000000050");
    CHECK(r.success);
    CHECK(contains(r.message, "B21"));
    CHECK_EQ(statusOf(sys, "B21"), std::string("Confirmed"));

    // E8 is full (B13) -> next booking waits behind B14.
    r = sys.bookTicket("E8", "C51", "Second New", "+20 100 555 0000");
    CHECK(r.success);
    CHECK(contains(r.message, "B22"));
    CHECK_EQ(waitingIds(sys, "E8"), std::string("B14,B22"));

    // The cleaned-up state can be saved and loaded again.
    CHECK(sys.saveToFile(file2));
    TicketSystem reloaded;
    CHECK(reloaded.loadFromFile(file2));
    CHECK_EQ(reloaded.getEventCount(), 3);
    CHECK_EQ(confirmedIds(reloaded, "E1"), std::string("B1,B2"));
    CHECK_EQ(waitingIds(reloaded, "E1"), std::string("B4,BAD"));
    CHECK_EQ(waitingIds(reloaded, "E8"), std::string("B14,B22"));
    CHECK_EQ(confirmedIds(reloaded, "E7"), std::string("B21"));
    CHECK_EQ(statusOf(reloaded, "B20"), std::string("Cancelled"));

    // A file with only garbage lines loads as an empty system, and IDs start at B1.
    writeFile(onlyBad, "\r\nGARBAGE|1|2\r\nEVENT|too|few\r\nBOOKING|only|three\r\n");
    TicketSystem emptyish;
    CHECK(emptyish.loadFromFile(onlyBad));
    CHECK_EQ(emptyish.getEventCount(), 0);
    CHECK(emptyish.addEvent("E9", "After Garbage", dateOffset(4), 2).success);
    r = emptyish.bookTicket("E9", "C1", "First Customer", "01000000001");
    CHECK(r.success);
    CHECK(contains(r.message, "B1"));

    std::remove(file.c_str());
    std::remove(onlyBad.c_str());
    std::remove(file2.c_str());
}

// ===========================================================================
// 6. The file format cannot be broken by odd characters in names
// ===========================================================================
static void testSaveSanitizesFields() {
    std::cout << "  testSaveSanitizesFields\n";
    const std::string file = "part5_sanitize.tmp";

    TicketSystem sys;
    CHECK(sys.addEvent("E1", "Clean Event", dateOffset(3), 5).success);
    // A newline inside a name would normally split the record into two lines.
    CHECK(sys.bookTicket("E1", "C1", "Ali\nKhan", "01000000001").success);
    // '|' is rejected by the booking validation itself.
    CHECK(!sys.bookTicket("E1", "C2", "Pipe|Name", "01000000002").success);

    CHECK(sys.saveToFile(file));
    const std::string content = readFile(file);
    std::vector<std::string> lines = splitLines(content);
    CHECK_EQ(lines.size(), static_cast<std::size_t>(2));   // 1 event + 1 booking
    if (lines.size() == 2) {
        CHECK_EQ(lines[0], "EVENT|E1|Clean Event|" + dateOffset(3) + "|5");
        CHECK_EQ(lines[1], "BOOKING|B1|C1|Ali Khan|01000000001|E1|Confirmed|1");
    }

    TicketSystem loaded;
    CHECK(loaded.loadFromFile(file));
    const Booking* b = loaded.searchByBookingId("B1");
    CHECK(b != nullptr);
    if (b != nullptr) CHECK_EQ(b->getCustomer().getName(), std::string("Ali Khan"));

    std::remove(file.c_str());
}

// ===========================================================================
int main() {
    std::cout << "Running Part 5 tests (validation + file I/O)...\n";

    testDateValidation();
    testPhoneValidation();
    testRoundTrip();
    testFileBasics();
    testLoaderRobustness();
    testSaveSanitizesFields();

    std::cout << "\n" << (g_checks - g_failures) << " / " << g_checks << " checks passed.\n";
    if (g_failures == 0) {
        std::cout << "ALL PART 5 TESTS PASSED.\n";
        return 0;
    }
    std::cout << g_failures << " CHECK(S) FAILED.\n";
    return 1;
}
