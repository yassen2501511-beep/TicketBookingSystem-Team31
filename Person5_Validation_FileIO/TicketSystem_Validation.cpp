// Person 5 - input validation
// These functions clean and check user input before TicketSystem changes any data.
// They only return true/false; they never modify the system.
#include "TicketSystem.h"
#include <cctype>    // isspace
#include <ctime>     // time, localtime
#include <string>    // string, stoi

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
    tm today = *localtime(&now);

    int year  = today.tm_year + 1900;
    int month = today.tm_mon + 1;
    int day   = today.tm_mday;

    return year * 10000L + month * 100L + day;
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
    // 1. Check shape: YYYY-MM-DD
    if (date.size() != 10 || date[4] != '-' || date[7] != '-') {
        errorMessage = "Invalid date. Use YYYY-MM-DD (e.g. 2026-12-31).";
        return false;
    }
    for (size_t i = 0; i < 10; ++i) {
        if (i != 4 && i != 7 && (date[i] < '0' || date[i] > '9')) {
            errorMessage = "Invalid date. Use YYYY-MM-DD (e.g. 2026-12-31).";
            return false;
        }
    }

    // Extract numbers (safe because shape is already verified)
    int year  = stoi(date.substr(0, 4));
    int month = stoi(date.substr(5, 2));
    int day   = stoi(date.substr(8, 2));

    // 2. Check real calendar date
    if (year < 1 || month < 1 || month > 12) {
        errorMessage = "Invalid date. Month must be between 01 and 12.";
        return false;
    }
    if (day < 1 || day > daysInMonth(year, month)) {
        errorMessage = "Invalid date. That day does not exist in the chosen month.";
        return false;
    }

    // 3. Check strictly after today
    long dateNumber = year * 10000L + month * 100L + day;
    if (dateNumber <= todayAsNumber()) {
        errorMessage = "Invalid date. Please enter a future date.";
        return false;
    }

    return true;
}
