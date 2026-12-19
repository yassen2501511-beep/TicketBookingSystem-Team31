#ifndef BOOKING_H
#define BOOKING_H

#include <string>
#include "Customer.h"

enum BookingStatus { Confirmed, Waiting, Cancelled };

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
    Booking(std::string bookingId, Customer customer, std::string eventId,
            BookingStatus status, int sequence);

    std::string getBookingId() const;
    Customer getCustomer() const;
    std::string getEventId() const;
    BookingStatus getStatus() const;
    int getSequence() const;
    std::string getStatusText() const;

    void setStatus(BookingStatus newStatus);
};

#endif
