// Owner: Person 3
// Part of the TicketSystem class (its member functions are split over several .cpp files).
#include "TicketSystem.h"

std::string TicketSystem::makeKey(const std::string& customerId, const std::string& eventId) {
    return customerId + "|" + eventId;
}

// Insertion sort by creation order (lists are small).
void TicketSystem::sortBySequence(DynamicArray<Booking*>& list) {
    for (int i = 1; i < list.size(); ++i) {
        Booking* current = list[i];
        int j = i - 1;
        while (j >= 0 && list[j]->getSequence() > current->getSequence()) {
            list[j + 1] = list[j];
            --j;
        }
        list[j + 1] = current;
    }
}

const Booking* TicketSystem::searchByBookingId(const std::string& bookingId) {
    return bookings.get(trim(bookingId));
}

void TicketSystem::searchByCustomerId(const std::string& customerIdIn, DynamicArray<Booking*>& result) {
    std::string customerId = trim(customerIdIn);
    DynamicArray<Booking*> all;
    bookings.collectValues(all);
    for (int i = 0; i < all.size(); ++i) {
        if (all[i]->getCustomer().getId() == customerId) result.add(all[i]);
    }
    sortBySequence(result);
}

bool TicketSystem::getConfirmedBookings(const std::string& eventId, DynamicArray<Booking*>& result) {
    if (findEvent(eventId) == nullptr) return false;
    DynamicArray<Booking*> all;
    bookings.collectValues(all);
    for (int i = 0; i < all.size(); ++i) {
        if (all[i]->getEventId() == eventId && all[i]->getStatus() == BookingStatus::Confirmed)
            result.add(all[i]);
    }
    sortBySequence(result);
    return true;
}
