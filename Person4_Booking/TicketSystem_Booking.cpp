// Person 4 - booking a ticket
#include "TicketSystem.h"
using namespace std;

// Confirms the booking if the event has a free seat, otherwise adds it to the
// back of the event's waiting queue. Every check runs before any data changes.
OperationResult TicketSystem::bookTicket(const string& eventIdIn, const string& customerIdIn,
                                         const string& nameIn, const string& phoneIn)
{
    string eventId = trim(eventIdIn);
    string customerId = trim(customerIdIn);
    string name = trim(nameIn);
    string phone = trim(phoneIn);

    if (customerId.empty() || name.empty() || phone.empty())
        return {false, "Customer ID, name and phone number must not be empty, for example ID S1001, name Ali Hassan, phone 01001234567."};

    // '|' is the separator in the save file
    if (customerId.find('|') != string::npos || name.find('|') != string::npos)
        return {false, "Customer ID and name must not contain the '|' character, for example S1001 and Ali Hassan."};

    if (!isValidPhone(phone))
        return {false, "Phone number is invalid. Use 7 to 15 digits, with spaces or - allowed and + only at the start, for example 01001234567 or +20 100 123 4567."};

    Event* event = findEvent(eventId);
    if (event == nullptr)
        return {false, "Event '" + eventId + "' does not exist."};

    // Hash map lookup, O(1) average: one active booking per customer per event.
    string key = makeKey(customerId, eventId);
    if (activeBookings.contains(key))
        return {false, "Customer '" + customerId + "' already has a booking or waiting request for this event."};

    int number = nextBookingNumber++;
    string bookingId = "B" + to_string(number);
    BookingStatus status = event->isFull() ? Waiting : Confirmed;

    bookings.insert(bookingId, Booking(bookingId, Customer(customerId, name, phone), eventId, status, number));
    activeBookings.insert(key, bookingId);

    if (status == Confirmed)
    {
        event->addConfirmed();
        return {true, "Booking " + bookingId + " confirmed for " + name + "."};
    }

    // Full: join the back of the waiting queue (FIFO).
    event->getWaitingList().enqueue(bookingId);
    int position = event->getWaitingList().size();
    return {true, "Event is full. " + name + " added to the waiting list (position " +
                  to_string(position) + ", booking " + bookingId + ")."};
}
