#include "Booking.h"
using namespace std;

Booking::Booking() : status(Cancelled), sequence(0) {}

Booking::Booking(const string& bookingId, const Customer& customer, const string& eventId,
                 BookingStatus status, int sequence)
    : bookingId(bookingId), customer(customer), eventId(eventId),
      status(status), sequence(sequence) {}

const string& Booking::getBookingId() const { return bookingId; }
const Customer& Booking::getCustomer() const { return customer; }
const string& Booking::getEventId() const { return eventId; }
BookingStatus Booking::getStatus() const { return status; }
int Booking::getSequence() const { return sequence; }

string Booking::getStatusText() const
{
    switch (status)
    {
    case Confirmed: return "Confirmed";
    case Waiting:   return "Waiting";
    default:        return "Cancelled";
    }
}

void Booking::setStatus(BookingStatus newStatus)
{
    status = newStatus;
}
