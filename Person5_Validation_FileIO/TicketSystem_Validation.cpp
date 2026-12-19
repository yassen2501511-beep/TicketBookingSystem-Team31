// Person 5 - input validation
// These functions clean and check user input before TicketSystem changes any data.
// They only return true/false; they never modify the system.
#include "TicketSystem.h"
#include <cctype>    // isspace
#include <cstdlib>   // atoi
#include <ctime>     // time, localtime
#include <string>

using namespace std;

namespace {

// Leap year rule: divisible by 4, except centuries, except every 400 years.
bool isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

// Days in a month. February gets 29 in a leap year.
int daysInMonth(int year, int month) {
    static const int days[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2 && isLeapYear(year)) return 29;
    return days[month - 1];
}

// Today as YYYYMMDD (for example 20261219). Comparing these numbers is the same
// as comparing the dates, so "after today" is just one > check.
long todayAsNumber() {
    time_t now = time(nullptr);
    tm today;
#ifdef _MSC_VER
    localtime_s(&today, &now);
#else
    today = *localtime(&now);
#endif
    return (today.tm_year + 1900) * 10000L + (today.tm_mon + 1) * 100L + today.tm_mday;
}

} // namespace

// Removes spaces, tabs and newlines from both ends.
// "  Jazz Night  " -> "Jazz Night"; "   " -> "".
// Spaces inside the text stay.
string TicketSystem::trim(const string& text) {
    size_t start = 0;
    size_t end = text.size();

    // Cast to unsigned char because isspace is not safe with negative chars.
    while (start < end && isspace(static_cast<unsigned char>(text[start]))) ++start;
    while (end > start && isspace(static_cast<unsigned char>(text[end - 1]))) --end;

    return text.substr(start, end - start);
}

// Phone rules:
// - 7 to 15 digits, at most 25 characters
// - digits, spaces and '-' are allowed
// - '+' is allowed only as the first character
bool TicketSystem::isValidPhone(const string& phone) {
    if (phone.empty() || phone.size() > 25) return false;

    int digits = 0;
    for (size_t i = 0; i < phone.size(); ++i) {
        char c = phone[i];
        if (c >= '0' && c <= '9') {
            ++digits;
        } else if (c == '+') {
            if (i != 0) return false;   // +20... is fine, 0100+... is not
        } else if (c != '-' && c != ' ') {
            return false;
        }
    }
    return digits >= 7 && digits <= 15;
}

// Date rules:
// 1. exactly YYYY-MM-DD
// 2. a real date (month 1-12, day fits the month, leap years handled)
// 3. strictly after today (today is not enough)
// On failure, errorMessage is set so addEvent can show it to the user.
bool TicketSystem::isValidFutureDate(const string& date, string& errorMessage) {
    // 1. Shape.
    bool formatOk = (date.size() == 10 && date[4] == '-' && date[7] == '-');
    for (size_t i = 0; formatOk && i < date.size(); ++i) {
        if (i != 4 && i != 7 && (date[i] < '0' || date[i] > '9')) formatOk = false;
    }
    if (!formatOk) {
        errorMessage = "Invalid date. Please enter a complete date in the format YYYY-MM-DD (e.g. 2026-12-31).";
        return false;
    }

    // The string is in the right shape, so atoi is safe here.
    int year = atoi(date.substr(0, 4).c_str());
    int month = atoi(date.substr(5, 2).c_str());
    int day = atoi(date.substr(8, 2).c_str());

    // 2. Real calendar date.
    if (year < 1 || month < 1 || month > 12) {
        errorMessage = "Invalid date. The month must be between 01 and 12 and the year must be valid.";
        return false;
    }
    if (day < 1 || day > daysInMonth(year, month)) {
        errorMessage = "Invalid date. That day does not exist in the chosen month.";
        return false;
    }

    // 3. After today. <= rejects today and any past date.
    long todayValue = todayAsNumber();
    long enteredValue = year * 10000L + month * 100L + day;
    if (enteredValue <= todayValue) {
        errorMessage = "Invalid date. The event date must be after today's date.";
        return false;
    }
    return true;
}
