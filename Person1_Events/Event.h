#ifndef EVENT_H
#define EVENT_H

#include <string>
#include "Queue.h"

// An event with a limited number of tickets and a FIFO waiting list.
// The waiting list is our manual Queue that stores booking IDs.
class Event {
private:
    std::string eventId;
    std::string name;
    std::string date;
    int totalCapacity;
    int confirmedBookings;
    Queue<std::string> waitingList;   // booking IDs, first in = first promoted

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

    void addConfirmed();      // confirmedBookings + 1
    void removeConfirmed();   // confirmedBookings - 1 (frees a ticket)

    Queue<std::string>& getWaitingList();
};

#endif // EVENT_H
