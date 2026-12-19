#include "Booking.h"
using namespace std;

Booking::Booking()
{
    bookingId = "";
    eventId = "";
    status = Cancelled;
    sequence = 0;
}

Booking::Booking(string bookingId, Customer customer, string eventId,
                 BookingStatus status, int sequence)
{
    this->bookingId = bookingId;
    this->customer = customer;
    this->eventId = eventId;
    this->status = status;
    this->sequence = sequence;
}

string Booking::getBookingId() const
{
    return bookingId;
}

Customer Booking::getCustomer() const
{
    return customer;
}

string Booking::getEventId() const
{
    return eventId;
}

BookingStatus Booking::getStatus() const
{
    return status;
}

int Booking::getSequence() const
{
    return sequence;
}

string Booking::getStatusText() const
{
    if (status == Confirmed)
        return "Confirmed";
    if (status == Waiting)
        return "Waiting";
    return "Cancelled";
}

void Booking::setStatus(BookingStatus newStatus)
{
    status = newStatus;
}
