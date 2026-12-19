// Owner: Person 5
// Part of the TicketSystem class (its member functions are spread over several .cpp files).
//
// INPUT VALIDATION
// ----------------
// Input coming from the user is cleaned and checked with these functions before
// the system changes any data:
//   trim              - cleans a text field (spaces/tabs/newlines at both ends)
//   isValidPhone      - checks a phone number before a booking is accepted
//   isValidFutureDate - checks an event date before an event is created
//
// They are pure checks: they never add, remove or change anything in the
// system. On failure they return false (and for dates a message to show the
// user), so a rejected input can never leave half-created data behind.
#include "TicketSystem.h"
#include <cctype>    // isspace
#include <cstdlib>   // atoi
#include <ctime>     // time, localtime
#include <string>

using namespace std;   // only in this .cpp (never in the headers)

namespace {

// Gregorian leap-year rule:
//   divisible by 4  -> leap,  EXCEPT divisible by 100 -> not leap,
//                     EXCEPT divisible by 400 -> leap again.
// Examples: 2028 leap, 2027 not, 1900 not, 2000 leap.
bool isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

// Number of days in a month. month is already known to be 1..12.
// February is special because a leap year adds one day.
int daysInMonth(int year, int month) {
    static const int days[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2 && isLeapYear(year)) return 29;   // leap-year February
    return days[month - 1];                         // month 1 -> index 0
}

// Today's local date written as one number: YYYYMMDD (for example 20261219).
//
// Why a number? For dates in YYYYMMDD form, numeric order is the same as
// calendar order: 20261220 > 20261219. So "is my date after today?" becomes
// one comparison, with no need to add days or handle month lengths.
long todayAsNumber() {
    time_t now = time(nullptr);
    tm today;
#ifdef _MSC_VER
    localtime_s(&today, &now);      // safe version used by Visual Studio
#else
    today = *localtime(&now);       // POSIX / GCC version
#endif
    // tm_year counts from 1900 and tm_mon from 0, so +1900 and +1 fix them.
    return (today.tm_year + 1900) * 10000L + (today.tm_mon + 1) * 100L + today.tm_mday;
}

} // namespace

// trim: remove whitespace from BOTH ends of text, keep what is in the middle.
//
//   "  Jazz Night  "  -> "Jazz Night"
//   "  E1\t\r\n"      -> "E1"
//   "     "           -> ""
//
// Two indices move towards each other: start goes right over leading
// whitespace, end goes left over trailing whitespace. The answer is the slice
// between them. Internal spaces are never touched.
string TicketSystem::trim(const string& text) {
    size_t start = 0;
    size_t end = text.size();

    // isspace takes an int that must be representable as unsigned char; casting
    // prevents undefined behaviour for non-ASCII characters (negative char).
    while (start < end && isspace(static_cast<unsigned char>(text[start]))) ++start;
    while (end > start && isspace(static_cast<unsigned char>(text[end - 1]))) --end;

    return text.substr(start, end - start);   // second argument is a length, not an end index
}

// isValidPhone: true if phone is an acceptable phone number.
//
// Rules:
//   1. not empty, at most 25 characters;
//   2. only digits, spaces, '-' and '+', and '+' is allowed ONLY at index 0;
//   3. between 7 and 15 digits in total (international numbers have <= 15).
//
// The caller (bookTicket) has already trimmed the phone, so spaces at the very
// start/end are gone; spaces between groups, like "+20 100 123 4567", remain.
bool TicketSystem::isValidPhone(const string& phone) {
    if (phone.empty() || phone.size() > 25) return false;

    int digits = 0;
    for (size_t i = 0; i < phone.size(); ++i) {
        char c = phone[i];
        if (c >= '0' && c <= '9') {
            ++digits;
        } else if (c == '+') {
            if (i != 0) return false;      // "+20" is fine, "0100+123" is not
        } else if (c != '-' && c != ' ') {
            return false;                  // letters, tabs, dots, brackets ... rejected
        }
        // '-' and ' ' are allowed separators and simply do not count as digits.
    }
    return digits >= 7 && digits <= 15;
}

// isValidFutureDate: true if date is a REAL calendar date in YYYY-MM-DD form
// that lies STRICTLY after today. On failure, errorMessage explains the problem
// so addEvent can show it to the user.
//
// It works in three layers; the first failing layer returns false:
//   Layer 1 - shape:  exactly 10 chars, '-' at positions 4 and 7, rest digits
//   Layer 2 - real:   year >= 1, month 1..12, day 1..daysInMonth(year, month)
//   Layer 3 - future: the date as YYYYMMDD must be > today as YYYYMMDD
bool TicketSystem::isValidFutureDate(const string& date, string& errorMessage) {
    // ---- Layer 1: shape YYYY-MM-DD ----
    bool formatOk = (date.size() == 10 && date[4] == '-' && date[7] == '-');
    for (size_t i = 0; formatOk && i < date.size(); ++i) {
        if (i != 4 && i != 7 && (date[i] < '0' || date[i] > '9')) formatOk = false;
    }
    if (!formatOk) {
        errorMessage = "Invalid date. Please enter a complete date in the format YYYY-MM-DD (e.g. 2026-12-31).";
        return false;
    }

    // The shape is guaranteed now, so atoi is safe: the pieces are digits only.
    int year = atoi(date.substr(0, 4).c_str());
    int month = atoi(date.substr(5, 2).c_str());
    int day = atoi(date.substr(8, 2).c_str());

    // ---- Layer 2: does this date exist on the calendar? ----
    if (year < 1 || month < 1 || month > 12) {
        errorMessage = "Invalid date. The month must be between 01 and 12 and the year must be valid.";
        return false;
    }
    if (day < 1 || day > daysInMonth(year, month)) {
        errorMessage = "Invalid date. That day does not exist in the chosen month.";
        return false;
    }

    // ---- Layer 3: is it strictly after today? ----
    // Comparing YYYYMMDD numbers is the same as comparing the dates.
    // <= rejects today as well as any past date.
    long todayValue = todayAsNumber();
    long enteredValue = year * 10000L + month * 100L + day;
    if (enteredValue <= todayValue) {
        errorMessage = "Invalid date. The event date must be after today's date.";
        return false;
    }
    return true;
}
