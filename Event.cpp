#include "Event.h"

Event::Event(const std::string& id, const std::string& name,
    const std::string& date, int capacity)
    : eventId(id), name(name), date(date),
    totalCapacity(capacity), confirmedBookings(0) {
}

const std::string& Event::getId() const { 
    return eventId;
}

const std::string& Event::getName() const { 
    return name;
}

const std::string& Event::getDate() const { 
    return date; 
}

int Event::getCapacity() const { 
    return totalCapacity; 
}

int Event::getConfirmedCount() const {
    return confirmedBookings; 
}

int Event::getRemainingCapacity() const { 
    return (totalCapacity - confirmedBookings); 
}

bool Event::isFull() const { 
    return (confirmedBookings >= totalCapacity); 
}

void Event::addConfirmed() { 
    confirmedBookings++; 
}

void Event::removeConfirmed() {
    if (confirmedBookings > 0) 
        confirmedBookings--; 
}

Queue<std::string>& Event::getWaitingList() { 
    return waitingList; 
}
