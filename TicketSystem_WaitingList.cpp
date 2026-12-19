#include "TicketSystem.h"
#include <iostream>

using namespace std;

// Promote the next person from the waiting list.
Booking* TicketSystem::promoteNextWaiting(Event& event) {

    string bookingId;

    if (!event.getWaitingList().dequeue(bookingId)) {
        return nullptr;
    }

    Booking* booking = bookings.get(bookingId);

    if (booking == nullptr) {
        return nullptr;
    }

    booking->setStatus(BookingStatus::Confirmed);
    event.addConfirmed();

    return booking;
}


// Cancel a confirmed booking.
OperationResult TicketSystem::cancelConfirmedBooking(
    const string& eventId,
    const string& customerId) {

    if (customerId.empty()) {
        cout << "Customer ID must not be empty." << endl;
        return false;
    }

    Event* event = findEvent(eventId);

    if (event == nullptr) {
        cout << "Event does not exist." << endl;
        return false;
    }

    string key = makeKey(customerId, eventId);
    string* bookingIdPtr = activeBookings.get(key);

    if (bookingIdPtr == nullptr) {
        cout << "Customer has no booking for this event." << endl;
       return false;
    }

    Booking* booking = bookings.get(*bookingIdPtr);

    if (booking == nullptr) {
        cout << "Booking record not found." << endl;
       return false;
    }

    if (booking->getStatus() != BookingStatus::Confirmed) {
        cout << "This booking is on the waiting list. Use the waiting-list cancellation option." << endl;
        return false;
    }

    string cancelledName = booking->getCustomer().getName();

    booking->setStatus(BookingStatus::Cancelled);
    activeBookings.remove(key);
    event->removeConfirmed();

    Booking* promoted = promoteNextWaiting(*event);

    if (promoted != nullptr) {
        cout << "Booking of " << cancelledName << " cancelled. " << promoted->getCustomer().getName() << " was promoted from the waiting list and is now CONFIRMED." << endl;
    }
    else {
        cout << "Booking of " << cancelledName<< " cancelled."<< endl;
    }

    return true;
}


// Cancel a waiting-list request.
OperationResult TicketSystem::cancelWaitingRequest(
    const string& eventId,
    const string& customerId) {

    if (customerId.empty()) {
        cout << "Customer ID must not be empty." << endl;
        return false;
    }

    Event* event = findEvent(eventId);

    if (event == nullptr) {
        cout << "Event does not exist." << endl;
        return false;
    }

    string key = makeKey(customerId, eventId);
    string* bookingIdPtr = activeBookings.get(key);

    if (bookingIdPtr == nullptr) {
        cout << "Customer has no waiting-list request for this event." << endl;
        return false;
    }

    string bookingId = *bookingIdPtr;

    Booking* booking = bookings.get(bookingId);

    if (booking == nullptr) {
        cout << "Booking record not found." << endl;
        return false;
    }

    if (booking->getStatus() != BookingStatus::Waiting) {
        cout << "This booking is confirmed. Use the confirmed booking cancellation option." << endl;
        return false;
    }

    event->getWaitingList().remove(bookingId);
    booking->setStatus(BookingStatus::Cancelled);
    activeBookings.remove(key);

    cout << "Waiting-list request of "<< booking->getCustomer().getName() << " cancelled." << endl;

    return true;
}


// Get all bookings in the waiting list.
bool TicketSystem::getWaitingList(
    const string& eventId,
    DynamicArray<Booking*>& result) {

    Event* event = findEvent(eventId);

    if (event == nullptr) {
        return false;
    }

    DynamicArray<string> ids;
    event->getWaitingList().toArray(ids);

    for (int i = 0; i < ids.size(); i++) {

        Booking* booking = bookings.get(ids[i]);

        if (booking != nullptr) {
            result.add(booking);
        }
    }

    return true;
}
