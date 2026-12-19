// Owner: Person 1
// Part of the TicketSystem class (its member functions are split over several .cpp files).
#include "TicketSystem.h"

TicketSystem::TicketSystem() : nextBookingNumber(1) {}

TicketSystem::~TicketSystem() {
    // Events are stored as pointers, so we must delete them ourselves.
    for (int i = 0; i < events.size(); ++i) delete events[i];
}

Event* TicketSystem::findEvent(const std::string& eventId) {
    // Linear search in the dynamic array. O(number of events)
    for (int i = 0; i < events.size(); ++i) {
        if (events[i]->getId() == eventId) return events[i];
    }
    return nullptr;
}

int TicketSystem::getEventCount() const { return events.size(); }

Event* TicketSystem::getEventAt(int index) { return events[index]; }

OperationResult TicketSystem::addEvent(const std::string& eventIdIn, const std::string& nameIn,
                                       const std::string& dateIn, int capacity) {
    std::string eventId = trim(eventIdIn);
    std::string name = trim(nameIn);
    std::string date = trim(dateIn);

    if (eventId.empty() || name.empty() || date.empty())
        return {false, "Event ID, name and date must not be empty."};
    if (eventId.find('|') != std::string::npos || name.find('|') != std::string::npos ||
        date.find('|') != std::string::npos)
        return {false, "Event ID, name and date must not contain the '|' character."};

    // Date validation (implemented in TicketSystem_Validation.cpp, Person 5)
    std::string dateError;
    if (!isValidFutureDate(date, dateError))
        return {false, dateError};

    if (capacity <= 0)
        return {false, "Capacity must be a positive whole number."};
    if (findEvent(eventId) != nullptr)
        return {false, "An event with ID '" + eventId + "' already exists."};

    events.add(new Event(eventId, name, date, capacity));
    return {true, "Event '" + name + "' added with " + std::to_string(capacity) + " tickets."};
}
