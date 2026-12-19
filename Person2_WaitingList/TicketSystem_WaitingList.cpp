// Owner: Person 2
// Part of the TicketSystem class (its member functions are split over several .cpp files).
#include "TicketSystem.h"

// PROMOTION: dequeue the first waiting booking (FIFO) and confirm it.
Booking* TicketSystem::promoteNextWaiting(Event& event) {
    std::string bookingId;
    if (!event.getWaitingList().dequeue(bookingId)) return nullptr;   // queue empty

    Booking* booking = bookings.get(bookingId);   // HashMap lookup
    if (booking == nullptr) return nullptr;

    booking->setStatus(BookingStatus::Confirmed);
    event.addConfirmed();
    return booking;
}

OperationResult TicketSystem::cancelConfirmedBooking(const std::string& eventIdIn,
                                                     const std::string& customerIdIn) {
    std::string eventId = trim(eventIdIn);
    std::string customerId = trim(customerIdIn);

    if (customerId.empty()) return {false, "Customer ID must not be empty."};
    Event* event = findEvent(eventId);
    if (event == nullptr) return {false, "Event '" + eventId + "' does not exist."};

    // HashMap lookup: does this customer have an active booking for this event?
    std::string key = makeKey(customerId, eventId);
    std::string* bookingIdPtr = activeBookings.get(key);
    if (bookingIdPtr == nullptr)
        return {false, "Customer '" + customerId + "' has no booking for this event."};

    Booking* booking = bookings.get(*bookingIdPtr);
    if (booking == nullptr) return {false, "Internal error: booking record not found."};
    if (booking->getStatus() != BookingStatus::Confirmed)
        return {false, "This booking is on the waiting list. Use 'Cancel Waiting List Request' instead."};

    // 1) Cancel the booking and free the ticket.
    std::string cancelledName = booking->getCustomer().getName();
    booking->setStatus(BookingStatus::Cancelled);
    activeBookings.remove(key);      // customer may book this event again later
    event->removeConfirmed();        // available tickets + 1

    // 2) Immediately check the waiting list. If it is empty, the ticket simply
    //    stays available (remaining capacity already increased above).
    Booking* promoted = promoteNextWaiting(*event);
    if (promoted != nullptr) {
        return {true, "Booking of " + cancelledName + " cancelled. " +
                      promoted->getCustomer().getName() + " (" + promoted->getBookingId() +
                      ") was promoted from the waiting list and is now CONFIRMED."};
    }
    return {true, "Booking of " + cancelledName + " cancelled. The waiting list is empty, so the ticket is available again."};
}

OperationResult TicketSystem::cancelWaitingRequest(const std::string& eventIdIn,
                                                   const std::string& customerIdIn) {
    std::string eventId = trim(eventIdIn);
    std::string customerId = trim(customerIdIn);

    if (customerId.empty()) return {false, "Customer ID must not be empty."};
    Event* event = findEvent(eventId);
    if (event == nullptr) return {false, "Event '" + eventId + "' does not exist."};

    std::string key = makeKey(customerId, eventId);
    std::string* bookingIdPtr = activeBookings.get(key);
    if (bookingIdPtr == nullptr)
        return {false, "Customer '" + customerId + "' has no waiting-list request for this event."};

    std::string bookingId = *bookingIdPtr;   // copy: the pointer dies when we remove the key
    Booking* booking = bookings.get(bookingId);
    if (booking == nullptr) return {false, "Internal error: booking record not found."};
    if (booking->getStatus() != BookingStatus::Waiting)
        return {false, "This booking is confirmed, not waiting. Use 'Cancel Confirmed Booking' instead."};

    event->getWaitingList().remove(bookingId);   // remove from the middle of the queue
    booking->setStatus(BookingStatus::Cancelled);
    activeBookings.remove(key);
    return {true, "Waiting-list request of " + booking->getCustomer().getName() + " cancelled."};
}

bool TicketSystem::getWaitingList(const std::string& eventId, DynamicArray<Booking*>& result) {
    Event* event = findEvent(eventId);
    if (event == nullptr) return false;

    // Read the queue in FIFO order, then look up each booking in the HashMap.
    DynamicArray<std::string> ids;
    event->getWaitingList().toArray(ids);
    for (int i = 0; i < ids.size(); ++i) {
        Booking* b = bookings.get(ids[i]);
        if (b != nullptr) result.add(b);
    }
    return true;
}
