#ifndef EVENT_H
#define EVENT_H

#include <string>
#include "Queue.h"   // for the waiting list (Queue stores booking IDs)


class Event {
private:
    std::string eventId;
    std::string name;
    std::string date;
    int totalCapacity;
    int confirmedBookings;
    Queue<std::string> waitingList;   // booking IDs (first in = first promoted)

public:
    Event(const std::string& id, const std::string& name,
        const std::string& date, int capacity);

    const std::string& getId() const;
    const std::string& getName() const;
    const std::string& getDate() const;
    int getCapacity() const;
    int getConfirmedCount() const;
    int getRemainingCapacity() const;
    bool isFull() const;

    void addConfirmed();      // confirmedBookings++
    void removeConfirmed();   // confirmedBookings-- (ticket is free now)

    Queue<std::string>& getWaitingList();
};

#endif 
