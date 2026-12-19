cmake_minimum_required(VERSION 3.16)
project(TicketBookingSystem LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# The GUI needs Qt, but the business logic (core) and the tests do not.
# Configure with -DBUILD_GUI=OFF to build and test the core on a machine without Qt.
option(BUILD_GUI "Build the Qt Widgets GUI (requires Qt 5 or Qt 6)" ON)

# Every folder is searched for headers, so "#include \"Queue.h\"" works everywhere.
include_directories(
    Person1_Events
    Person2_WaitingList
    Person3_HashMap_Search
    Person4_Booking
    Person5_Validation_FileIO
    Shared_GUI_and_Build
)

# Business logic + manual data structures (no Qt needed)
add_library(core STATIC
    Person1_Events/Event.cpp
    Person1_Events/TicketSystem_Events.cpp
    Person2_WaitingList/TicketSystem_WaitingList.cpp
    Person3_HashMap_Search/TicketSystem_Search.cpp
    Person4_Booking/Booking.cpp
    Person4_Booking/Customer.cpp
    Person4_Booking/TicketSystem_Booking.cpp
    Person5_Validation_FileIO/TicketSystem_Validation.cpp
    Person5_Validation_FileIO/TicketSystem_FileIO.cpp
)

# Qt GUI (Qt6 or Qt5)
if(BUILD_GUI)
    set(CMAKE_AUTOMOC ON)
    find_package(QT NAMES Qt6 Qt5 COMPONENTS Widgets REQUIRED)
    find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)
    add_executable(TicketBookingGUI
        Shared_GUI_and_Build/main.cpp
        Shared_GUI_and_Build/MainWindow.cpp
        Shared_GUI_and_Build/MainWindow.h
    )
    target_link_libraries(TicketBookingGUI core Qt${QT_VERSION_MAJOR}::Widgets)
endif()

# Automated tests for Part 5 (validation + file I/O).
# Run with: ctest --test-dir build --output-on-failure
include(CTest)
if(BUILD_TESTING)
    add_executable(test_part5 tests/test_part5.cpp)
    target_link_libraries(test_part5 core)
    add_test(NAME Part5_Tests COMMAND test_part5)
endif()
