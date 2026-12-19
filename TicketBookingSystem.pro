# Qt Creator project file (qmake). Open this file in Qt Creator and press Run.
QT += widgets
CONFIG += c++17

TARGET = TicketBookingSystem
TEMPLATE = app

INCLUDEPATH += Person1_Events Person2_WaitingList Person3_HashMap_Search \
               Person4_Booking Person5_Validation_FileIO Shared_GUI_and_Build

SOURCES += Shared_GUI_and_Build/main.cpp \
           Shared_GUI_and_Build/MainWindow.cpp \
           Person1_Events/Event.cpp \
           Person1_Events/TicketSystem_Events.cpp \
           Person2_WaitingList/TicketSystem_WaitingList.cpp \
           Person3_HashMap_Search/TicketSystem_Search.cpp \
           Person4_Booking/Booking.cpp \
           Person4_Booking/Customer.cpp \
           Person4_Booking/TicketSystem_Booking.cpp \
           Person5_Validation_FileIO/TicketSystem_Validation.cpp \
           Person5_Validation_FileIO/TicketSystem_FileIO.cpp

HEADERS += Shared_GUI_and_Build/MainWindow.h \
           Person1_Events/DynamicArray.h Person1_Events/Event.h \
           Person2_WaitingList/Queue.h \
           Person3_HashMap_Search/HashMap.h \
           Person4_Booking/Booking.h Person4_Booking/Customer.h Person4_Booking/TicketSystem.h
