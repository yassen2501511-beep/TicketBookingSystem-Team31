# Ticket Booking System with Waiting List

SWE210 Data Structures project, Team 31. C++ with a Qt GUI.

Each event has a fixed number of tickets. When an event is full, new customers join a waiting list. When a confirmed customer cancels, the first person on the waiting list gets the ticket. All data is saved to a text file and loaded again on the next start.

The use case scenarios are in [docs/USE_CASES.md](docs/USE_CASES.md).

## Data structures

We wrote all of them ourselves. The program uses no STL containers. Only the test file uses std::vector.

| Structure | File | Used for |
|---|---|---|
| DynamicArray | Person1_Events/DynamicArray.h | the list of events |
| Queue (linked list) | Person2_WaitingList/Queue.h | each event's waiting list, first in first out |
| HashMap (separate chaining) | Person3_HashMap_Search/HashMap.h | finding a booking by ID, and one active booking per customer per event |

## Parts

| Folder | Part |
|---|---|
| Person1_Events | DynamicArray, Event, adding and listing events |
| Person2_WaitingList | Queue, cancelling and promoting from the waiting list |
| Person3_HashMap_Search | HashMap and search |
| Person4_Booking | Customer, Booking, TicketSystem.h, booking a ticket |
| Person5_Validation_FileIO | input checks, saving and loading the file, tests |
| Shared_GUI_and_Build | Qt window and main |

TicketSystem is declared once in Person4_Booking/TicketSystem.h. Each person writes their own TicketSystem functions in their own .cpp file.

## Build

You need a C++17 compiler. The GUI also needs Qt 5 or Qt 6.

Qt Creator: open CMakeLists.txt and press Run.

Command line:

    cmake -S . -B build
    cmake --build build

Logic and tests only, without Qt:

    cmake -S . -B build -DBUILD_GUI=OFF
    cmake --build build
    ctest --test-dir build --output-on-failure

## Data file

The program saves to ticket_data.txt in the folder it runs from. One record per line:

    EVENT|eventId|name|date|capacity
    BOOKING|bookingId|customerId|name|phone|eventId|status|sequence

To try it with demo data, copy examples/sample_data.txt to ticket_data.txt next to the program.

Part 5 is explained in more detail in [Person5_Validation_FileIO/PART5_GUIDE.md](Person5_Validation_FileIO/PART5_GUIDE.md).
