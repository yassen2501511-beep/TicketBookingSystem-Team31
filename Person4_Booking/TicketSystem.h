#ifndef TICKETSYSTEM_H
#define TICKETSYSTEM_H

#include <string>
#include "DynamicArray.h"
#include "HashMap.h"
#include "Queue.h"
#include "Customer.h"
#include "Booking.h"
#include "Event.h"

// what every operation sends back to the GUI
struct OperationResult
{
    bool success;
    std::string message;
};

// The whole system. Each person writes their functions in their own .cpp file.
//
// events          -> dynamic array of all events
// bookings        -> hash map: bookingId -> Booking (every booking ever made)
// activeBookings  -> hash map: "customerId|eventId" -> bookingId
//                    (only bookings that are confirmed or waiting)
// each Event has its own Queue of bookingIds = the waiting list
class TicketSystem
{
private:
    DynamicArray<Event*> events;
    HashMap<Booking> bookings;
    HashMap<std::string> activeBookings;
    int nextBookingNumber;

    // not allowed to copy the system (it owns the events)
    TicketSystem(const TicketSystem& other);
    TicketSystem& operator=(const TicketSystem& other);

    Event* findEvent(const std::string& eventId);
    static std::string makeKey(const std::string& customerId, const std::string& eventId);
    static std::string trim(const std::string& text);
    static bool isValidPhone(const std::string& phone);
    static bool isValidFutureDate(const std::string& date, std::string& errorMessage);
    static void sortBySequence(DynamicArray<Booking*>& list);
    static void splitLine(const std::string& line, DynamicArray<std::string>& parts);
    Booking* promoteNextWaiting(Event& event);

public:
    TicketSystem();
    ~TicketSystem();

    // operations
    OperationResult addEvent(const std::string& eventId, const std::string& name,
                             const std::string& date, int capacity);
    OperationResult bookTicket(const std::string& eventId, const std::string& customerId,
                               const std::string& customerName, const std::string& phone);
    OperationResult cancelConfirmedBooking(const std::string& eventId, const std::string& customerId);
    OperationResult cancelWaitingRequest(const std::string& eventId, const std::string& customerId);

    // searching
    const Booking* searchByBookingId(const std::string& bookingId);
    void searchByCustomerId(const std::string& customerId, DynamicArray<Booking*>& result);

    // displaying
    int getEventCount() const;
    Event* getEventAt(int index);
    bool getConfirmedBookings(const std::string& eventId, DynamicArray<Booking*>& result);
    bool getWaitingList(const std::string& eventId, DynamicArray<Booking*>& result);

    // files
    bool saveToFile(const std::string& filename);
    bool loadFromFile(const std::string& filename);
};

#endif
