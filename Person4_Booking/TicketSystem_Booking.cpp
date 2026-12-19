// Person 4 - booking a ticket
#include "TicketSystem.h"
using namespace std;

static OperationResult makeResult(bool success, string message)
{
    OperationResult result;
    result.success = success;
    result.message = message;
    return result;
}

static bool hasBar(string text)
{
    for (int i = 0; i < (int)text.size(); i++)
    {
        if (text[i] == '|')
            return true;
    }
    return false;
}

OperationResult TicketSystem::bookTicket(const string& eventIdIn, const string& customerIdIn,
                                         const string& nameIn, const string& phoneIn)
{
    string eventId = trim(eventIdIn);
    string customerId = trim(customerIdIn);
    string name = trim(nameIn);
    string phone = trim(phoneIn);

    if (customerId == "" || name == "" || phone == "")
        return makeResult(false, "Customer ID, name and phone number must not be empty.");

    // '|' is the separator in the save file
    if (hasBar(customerId) || hasBar(name))
        return makeResult(false, "Customer ID and name must not contain the '|' character.");

    if (!isValidPhone(phone))
        return makeResult(false, "Phone number is invalid (digits, +, - or spaces, at least 7 digits).");

    Event* event = findEvent(eventId);
    if (event == nullptr)
        return makeResult(false, "Event '" + eventId + "' does not exist.");

    // same customer can't book the same event twice (confirmed or waiting)
    string key = makeKey(customerId, eventId);
    if (activeBookings.contains(key))
        return makeResult(false, "Customer '" + customerId + "' already has a booking or waiting request for this event.");

    Customer customer(customerId, name, phone);
    int number = nextBookingNumber;
    string bookingId = "B" + to_string(number);
    nextBookingNumber++;

    if (!event->isFull())
    {
        // there is a free ticket, so confirm it
        bookings.insert(bookingId, Booking(bookingId, customer, eventId, Confirmed, number));
        activeBookings.insert(key, bookingId);
        event->addConfirmed();
        return makeResult(true, "Booking " + bookingId + " confirmed for " + name + ".");
    }

    // event is full, so the customer goes to the back of the waiting queue
    bookings.insert(bookingId, Booking(bookingId, customer, eventId, Waiting, number));
    activeBookings.insert(key, bookingId);
    event->getWaitingList().enqueue(bookingId);

    int position = event->getWaitingList().size();
    return makeResult(true, "Event is full. " + name + " added to the waiting list (position " +
                      to_string(position) + ", booking " + bookingId + ").");
}
