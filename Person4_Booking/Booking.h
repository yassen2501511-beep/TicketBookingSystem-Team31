#ifndef BOOKING_H
#define BOOKING_H

#include <string>
#include "Customer.h"

enum BookingStatus { Confirmed, Waiting, Cancelled };

// One booking. A cancelled booking is kept (not deleted) so search still finds it.
class Booking
{
private:
    std::string bookingId;
    Customer customer;
    std::string eventId;
    BookingStatus status;
    int sequence;   // order the booking was made in (1, 2, 3, ...)

public:
    Booking();
    Booking(const std::string& bookingId, const Customer& customer, const std::string& eventId,
            BookingStatus status, int sequence);

    const std::string& getBookingId() const;
    const Customer& getCustomer() const;
    const std::string& getEventId() const;
    BookingStatus getStatus() const;
    int getSequence() const;
    std::string getStatusText() const;

    // The only setter: the waiting list code uses it to promote or cancel.
    void setStatus(BookingStatus newStatus);
};

#endif
