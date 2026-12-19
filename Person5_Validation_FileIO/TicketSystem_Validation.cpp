// Owner: Person 5
// Part of the TicketSystem class (its member functions are split over several .cpp files).
//
// This file contains the input-validation helpers used by the operations:
//   trim               -> removes spaces/tabs/newlines around user input
//   isValidPhone       -> checks a phone number before a booking is accepted
//   isValidFutureDate  -> checks an event date before an event is accepted
#include "TicketSystem.h"
#include <cctype>    // std::isspace
#include <cstdlib>   // std::atoi
#include <ctime>     // today's date

namespace {

bool isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

int daysInMonth(int year, int month) {
    static const int days[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2 && isLeapYear(year)) return 29;   // leap year: February has 29 days
    return days[month - 1];
}

// Today's local date written as one number: YYYYMMDD (e.g. 20261219).
// Comparing two such numbers is the same as comparing the two dates.
long todayAsNumber() {
    std::time_t now = std::time(nullptr);
    std::tm today;
#ifdef _MSC_VER
    localtime_s(&today, &now);
#else
    today = *std::localtime(&now);
#endif
    return (today.tm_year + 1900) * 10000L + (today.tm_mon + 1) * 100L + today.tm_mday;
}

} // namespace

// Remove every whitespace character (space, tab, '\r', '\n', ...) from both ends.
// Internal spaces are kept, so "  Jazz Night  " becomes "Jazz Night".
std::string TicketSystem::trim(const std::string& text) {
    std::size_t start = 0;
    std::size_t end = text.size();
    while (start < end && std::isspace(static_cast<unsigned char>(text[start]))) ++start;
    while (end > start && std::isspace(static_cast<unsigned char>(text[end - 1]))) --end;
    return text.substr(start, end - start);
}

// A phone number may contain digits, spaces, '-' and one leading '+'.
// It must contain between 7 and 15 digits (15 is the maximum length of an
// international phone number) and must not be longer than 25 characters.
bool TicketSystem::isValidPhone(const std::string& phone) {
    if (phone.empty() || phone.size() > 25) return false;

    int digits = 0;
    for (std::size_t i = 0; i < phone.size(); ++i) {
        char c = phone[i];
        if (c >= '0' && c <= '9') {
            ++digits;
        } else if (c == '+') {
            if (i != 0) return false;          // '+' is only allowed at the very start
        } else if (c != '-' && c != ' ') {
            return false;                      // any other character is not allowed
        }
    }
    return digits >= 7 && digits <= 15;
}

// Date must be a complete, real calendar date in YYYY-MM-DD form, strictly after today.
bool TicketSystem::isValidFutureDate(const std::string& date, std::string& errorMessage) {
    bool formatOk = (date.size() == 10 && date[4] == '-' && date[7] == '-');
    for (std::size_t i = 0; formatOk && i < date.size(); ++i)
        if (i != 4 && i != 7 && (date[i] < '0' || date[i] > '9')) formatOk = false;
    if (!formatOk) {
        errorMessage = "Invalid date. Please enter a complete date in the format YYYY-MM-DD (e.g. 2026-12-31).";
        return false;
    }

    int year = std::atoi(date.substr(0, 4).c_str());
    int month = std::atoi(date.substr(5, 2).c_str());
    int day = std::atoi(date.substr(8, 2).c_str());

    if (year < 1 || month < 1 || month > 12) {
        errorMessage = "Invalid date. The month must be between 01 and 12 and the year must be valid.";
        return false;
    }

    if (day < 1 || day > daysInMonth(year, month)) {
        errorMessage = "Invalid date. That day does not exist in the chosen month.";
        return false;
    }

    long todayValue = todayAsNumber();
    long enteredValue = year * 10000L + month * 100L + day;
    if (enteredValue <= todayValue) {
        errorMessage = "Invalid date. The event date must be after today's date.";
        return false;
    }
    return true;
}
