#include "MainWindow.h"

#include <QTabWidget>
#include <QPushButton>
#include <QLabel>
#include <QLineEdit>
#include <QComboBox>
#include <QTableWidget>
#include <QHeaderView>
#include <QMessageBox>
#include <QVBoxLayout>
#include <QHBoxLayout>

using namespace std;

namespace {

// File where all events and bookings are saved (next to the program's working folder).
const char* DATA_FILE = "ticket_data.txt";

// A row with a label on the left and an input widget on the right.
QHBoxLayout* makeRow(const QString& labelText, QWidget* field) {
    QHBoxLayout* row = new QHBoxLayout;
    QLabel* label = new QLabel(labelText);
    label->setMinimumWidth(110);
    row->addWidget(label);
    row->addWidget(field);
    return row;
}

void setupTable(QTableWidget* table, const QStringList& headers) {
    table->setColumnCount(headers.size());
    table->setHorizontalHeaderLabels(headers);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->verticalHeader()->setVisible(false);
    table->setAlternatingRowColors(true);
}

void setCell(QTableWidget* table, int row, int col, const QString& text) {
    table->setItem(row, col, new QTableWidgetItem(text));
}

QString toQ(const string& s) { return QString::fromStdString(s); }

} // namespace

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("Ticket Booking System with Waiting List");
    resize(1000, 600);

    tabs = new QTabWidget(this);
    tabs->addTab(createAddEventPage(),        "Add Event");
    tabs->addTab(createDisplayEventsPage(),   "Display Events");
    tabs->addTab(createBookTicketPage(),      "Book Ticket");
    tabs->addTab(createCancelConfirmedPage(), "Cancel Confirmed");
    tabs->addTab(createCancelWaitingPage(),   "Cancel Waiting");
    tabs->addTab(createSearchPage(),          "Search Booking");
    tabs->addTab(createConfirmedPage(),       "Confirmed Bookings");
    tabs->addTab(createWaitingPage(),         "Waiting List");
    setCentralWidget(tabs);

    system.loadFromFile(DATA_FILE);   // load saved data (nothing happens on the first run)
    refreshAll();
}

// Pages

QWidget* MainWindow::createAddEventPage() {
    QWidget* page = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(page);

    eventIdEdit = new QLineEdit;
    eventIdEdit->setPlaceholderText("e.g. EV1");
    eventNameEdit = new QLineEdit;
    eventNameEdit->setPlaceholderText("e.g. MIU Music Club Concert");
    eventDateEdit = new QLineEdit;
    eventDateEdit->setPlaceholderText("e.g. 2027-03-15");
    eventCapacityEdit = new QLineEdit;
    eventCapacityEdit->setPlaceholderText("e.g. 3");

    layout->addWidget(new QLabel("<b>Add a new event</b>"));
    layout->addLayout(makeRow("Event ID:", eventIdEdit));
    layout->addLayout(makeRow("Event name:", eventNameEdit));
    layout->addLayout(makeRow("Event date:", eventDateEdit));
    layout->addLayout(makeRow("Ticket capacity:", eventCapacityEdit));

    QPushButton* button = new QPushButton("Add Event");
    button->setObjectName("primaryButton");
    connect(button, &QPushButton::clicked, this, &MainWindow::onAddEvent);
    layout->addWidget(button);
    layout->addStretch();
    return page;
}

QWidget* MainWindow::createDisplayEventsPage() {
    QWidget* page = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(page);

    layout->addWidget(new QLabel("<b>All events</b>"));
    eventsTable = new QTableWidget;
    setupTable(eventsTable, {"Event ID", "Name", "Date", "Capacity", "Confirmed", "Remaining", "Waiting"});
    layout->addWidget(eventsTable);

    QPushButton* refresh = new QPushButton("Refresh");
    refresh->setObjectName("tealButton");
    connect(refresh, &QPushButton::clicked, this, &MainWindow::refreshAll);
    layout->addWidget(refresh);
    return page;
}

QWidget* MainWindow::createBookTicketPage() {
    QWidget* page = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(page);

    bookEventCombo = new QComboBox;
    bookCustomerIdEdit = new QLineEdit;
    bookCustomerIdEdit->setPlaceholderText("e.g. S1001");
    bookNameEdit = new QLineEdit;
    bookNameEdit->setPlaceholderText("e.g. Ali Hassan");
    bookPhoneEdit = new QLineEdit;
    bookPhoneEdit->setPlaceholderText("e.g. 01001234567");

    layout->addWidget(new QLabel("<b>Book a ticket</b> (if the event is full, the customer joins the waiting list)"));
    layout->addLayout(makeRow("Event:", bookEventCombo));
    layout->addLayout(makeRow("Customer ID:", bookCustomerIdEdit));
    layout->addLayout(makeRow("Customer name:", bookNameEdit));
    layout->addLayout(makeRow("Phone number:", bookPhoneEdit));

    QPushButton* button = new QPushButton("Book Ticket");
    button->setObjectName("primaryButton");
    connect(button, &QPushButton::clicked, this, &MainWindow::onBookTicket);
    layout->addWidget(button);
    layout->addStretch();
    return page;
}

QWidget* MainWindow::createCancelConfirmedPage() {
    QWidget* page = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(page);

    cancelConfirmedEventCombo = new QComboBox;
    cancelConfirmedCustomerEdit = new QLineEdit;
    cancelConfirmedCustomerEdit->setPlaceholderText("e.g. S1001");

    layout->addWidget(new QLabel("<b>Cancel a confirmed booking</b> (the first waiting customer is promoted automatically)"));
    layout->addLayout(makeRow("Event:", cancelConfirmedEventCombo));
    layout->addLayout(makeRow("Customer ID:", cancelConfirmedCustomerEdit));

    QPushButton* button = new QPushButton("Cancel Confirmed Booking");
    button->setObjectName("redButton");
    connect(button, &QPushButton::clicked, this, &MainWindow::onCancelConfirmed);
    layout->addWidget(button);
    layout->addStretch();
    return page;
}

QWidget* MainWindow::createCancelWaitingPage() {
    QWidget* page = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(page);

    cancelWaitingEventCombo = new QComboBox;
    cancelWaitingCustomerEdit = new QLineEdit;
    cancelWaitingCustomerEdit->setPlaceholderText("e.g. S1004");

    layout->addWidget(new QLabel("<b>Cancel a waiting-list request</b>"));
    layout->addLayout(makeRow("Event:", cancelWaitingEventCombo));
    layout->addLayout(makeRow("Customer ID:", cancelWaitingCustomerEdit));

    QPushButton* button = new QPushButton("Cancel Waiting List Request");
    button->setObjectName("redButton");
    connect(button, &QPushButton::clicked, this, &MainWindow::onCancelWaiting);
    layout->addWidget(button);
    layout->addStretch();
    return page;
}

QWidget* MainWindow::createSearchPage() {
    QWidget* page = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(page);

    searchTypeCombo = new QComboBox;
    searchTypeCombo->addItem("Booking ID");
    searchTypeCombo->addItem("Customer ID");
    searchEdit = new QLineEdit;
    searchEdit->setPlaceholderText("e.g. B1 or S1001");

    layout->addWidget(new QLabel("<b>Search for a booking</b>"));
    layout->addLayout(makeRow("Search by:", searchTypeCombo));
    layout->addLayout(makeRow("Value:", searchEdit));

    QPushButton* button = new QPushButton("Search");
    button->setObjectName("tealButton");
    connect(button, &QPushButton::clicked, this, &MainWindow::onSearch);
    layout->addWidget(button);

    searchTable = new QTableWidget;
    setupTable(searchTable, {"Booking ID", "Event ID", "Customer ID", "Name", "Phone", "Status"});
    layout->addWidget(searchTable);
    return page;
}

QWidget* MainWindow::createConfirmedPage() {
    QWidget* page = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(page);

    confirmedEventCombo = new QComboBox;
    connect(confirmedEventCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::fillConfirmedTable);

    layout->addWidget(new QLabel("<b>Confirmed bookings of an event</b>"));
    layout->addLayout(makeRow("Event:", confirmedEventCombo));

    confirmedTable = new QTableWidget;
    setupTable(confirmedTable, {"Booking ID", "Customer ID", "Name", "Phone"});
    layout->addWidget(confirmedTable);
    return page;
}

QWidget* MainWindow::createWaitingPage() {
    QWidget* page = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(page);

    waitingEventCombo = new QComboBox;
    connect(waitingEventCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::fillWaitingTable);

    layout->addWidget(new QLabel("<b>Waiting list of an event</b> (first in line is promoted first)"));
    layout->addLayout(makeRow("Event:", waitingEventCombo));

    waitingTable = new QTableWidget;
    setupTable(waitingTable, {"Position", "Booking ID", "Customer ID", "Name", "Phone"});
    layout->addWidget(waitingTable);
    return page;
}

// Button handlers, they only call TicketSystem

void MainWindow::onAddEvent() {
    bool ok = false;
    int capacity = eventCapacityEdit->text().trimmed().toInt(&ok);
    if (!ok) capacity = -1;   // TicketSystem rejects -1 as an invalid capacity

    OperationResult result = system.addEvent(eventIdEdit->text().toStdString(),
                                             eventNameEdit->text().toStdString(),
                                             eventDateEdit->text().toStdString(),
                                             capacity);
    showResult(result);
    if (result.success) {
        eventIdEdit->clear();
        eventNameEdit->clear();
        eventDateEdit->clear();
        eventCapacityEdit->clear();
        saveData();
        refreshAll();
    }
}

void MainWindow::onBookTicket() {
    QString eventId = selectedEventId(bookEventCombo);
    if (eventId.isEmpty()) {
        QMessageBox::warning(this, "Error", "Please add an event first.");
        return;
    }
    OperationResult result = system.bookTicket(eventId.toStdString(),
                                               bookCustomerIdEdit->text().toStdString(),
                                               bookNameEdit->text().toStdString(),
                                               bookPhoneEdit->text().toStdString());
    showResult(result);
    if (result.success) {
        bookCustomerIdEdit->clear();
        bookNameEdit->clear();
        bookPhoneEdit->clear();
        saveData();
        refreshAll();
    }
}

void MainWindow::onCancelConfirmed() {
    QString eventId = selectedEventId(cancelConfirmedEventCombo);
    if (eventId.isEmpty()) {
        QMessageBox::warning(this, "Error", "Please add an event first.");
        return;
    }
    // Ask the user to confirm before cancelling
    QString customerId = cancelConfirmedCustomerEdit->text().trimmed();
    if (QMessageBox::question(this, "Confirm cancellation",
            "Are you sure you want to cancel the confirmed booking of customer '" + customerId + "'?",
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
        return;
    }
    OperationResult result = system.cancelConfirmedBooking(eventId.toStdString(),
                                                           cancelConfirmedCustomerEdit->text().toStdString());
    showResult(result);
    if (result.success) {
        cancelConfirmedCustomerEdit->clear();
        saveData();
        refreshAll();
    }
}

void MainWindow::onCancelWaiting() {
    QString eventId = selectedEventId(cancelWaitingEventCombo);
    if (eventId.isEmpty()) {
        QMessageBox::warning(this, "Error", "Please add an event first.");
        return;
    }
    // Ask the user to confirm before cancelling
    QString customerId = cancelWaitingCustomerEdit->text().trimmed();
    if (QMessageBox::question(this, "Confirm cancellation",
            "Are you sure you want to cancel the waiting-list request of customer '" + customerId + "'?",
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
        return;
    }
    OperationResult result = system.cancelWaitingRequest(eventId.toStdString(),
                                                         cancelWaitingCustomerEdit->text().toStdString());
    showResult(result);
    if (result.success) {
        cancelWaitingCustomerEdit->clear();
        saveData();
        refreshAll();
    }
}

void MainWindow::onSearch() {
    searchTable->setRowCount(0);
    string value = searchEdit->text().trimmed().toStdString();
    if (value.empty()) {
        QMessageBox::warning(this, "Error", "Please enter a value to search for.");
        return;
    }

    DynamicArray<Booking*> found;
    if (searchTypeCombo->currentIndex() == 0) {
        const Booking* booking = system.searchByBookingId(value);
        if (booking != nullptr) found.add(const_cast<Booking*>(booking));
    } else {
        system.searchByCustomerId(value, found);
    }

    if (found.isEmpty()) {
        QMessageBox::information(this, "Search", "No booking found.");
        return;
    }

    for (int i = 0; i < found.size(); ++i) {
        const Booking* b = found[i];
        int row = searchTable->rowCount();
        searchTable->insertRow(row);
        setCell(searchTable, row, 0, toQ(b->getBookingId()));
        setCell(searchTable, row, 1, toQ(b->getEventId()));
        setCell(searchTable, row, 2, toQ(b->getCustomer().getId()));
        setCell(searchTable, row, 3, toQ(b->getCustomer().getName()));
        setCell(searchTable, row, 4, toQ(b->getCustomer().getPhone()));
        setCell(searchTable, row, 5, toQ(b->getStatusText()));
    }
}

// Helpers

void MainWindow::showResult(const OperationResult& result) {
    if (result.success) QMessageBox::information(this, "Success", toQ(result.message));
    else QMessageBox::warning(this, "Error", toQ(result.message));
}

// Save all data to the file; warn the user if that is not possible.
void MainWindow::saveData() {
    if (!system.saveToFile(DATA_FILE))
        QMessageBox::warning(this, "Error", "Could not save the data file.");
}

QString MainWindow::selectedEventId(QComboBox* combo) {
    if (combo->currentIndex() < 0) return QString();
    return combo->currentData().toString();
}

// Fill a combo box with all events, keeping the current selection if possible.
void MainWindow::populateCombo(QComboBox* combo) {
    QString previous = selectedEventId(combo);
    combo->blockSignals(true);
    combo->clear();
    for (int i = 0; i < system.getEventCount(); ++i) {
        Event* e = system.getEventAt(i);
        combo->addItem(toQ(e->getId()) + " - " + toQ(e->getName()), toQ(e->getId()));
    }
    int index = combo->findData(previous);
    combo->setCurrentIndex(index >= 0 ? index : (combo->count() > 0 ? 0 : -1));
    combo->blockSignals(false);
}

void MainWindow::refreshAll() {
    searchTable->setRowCount(0);   // old search results may be outdated after a change
    populateCombo(bookEventCombo);
    populateCombo(cancelConfirmedEventCombo);
    populateCombo(cancelWaitingEventCombo);
    populateCombo(confirmedEventCombo);
    populateCombo(waitingEventCombo);
    fillEventsTable();
    fillConfirmedTable();
    fillWaitingTable();
}

void MainWindow::fillEventsTable() {
    eventsTable->setRowCount(0);
    for (int i = 0; i < system.getEventCount(); ++i) {
        Event* e = system.getEventAt(i);
        int row = eventsTable->rowCount();
        eventsTable->insertRow(row);
        setCell(eventsTable, row, 0, toQ(e->getId()));
        setCell(eventsTable, row, 1, toQ(e->getName()));
        setCell(eventsTable, row, 2, toQ(e->getDate()));
        setCell(eventsTable, row, 3, QString::number(e->getCapacity()));
        setCell(eventsTable, row, 4, QString::number(e->getConfirmedCount()));
        setCell(eventsTable, row, 5, QString::number(e->getRemainingCapacity()));
        setCell(eventsTable, row, 6, QString::number(e->getWaitingList().size()));
    }
}

void MainWindow::fillConfirmedTable() {
    confirmedTable->setRowCount(0);
    QString eventId = selectedEventId(confirmedEventCombo);
    if (eventId.isEmpty()) return;

    DynamicArray<Booking*> list;
    system.getConfirmedBookings(eventId.toStdString(), list);
    for (int i = 0; i < list.size(); ++i) {
        const Booking* b = list[i];
        int row = confirmedTable->rowCount();
        confirmedTable->insertRow(row);
        setCell(confirmedTable, row, 0, toQ(b->getBookingId()));
        setCell(confirmedTable, row, 1, toQ(b->getCustomer().getId()));
        setCell(confirmedTable, row, 2, toQ(b->getCustomer().getName()));
        setCell(confirmedTable, row, 3, toQ(b->getCustomer().getPhone()));
    }
}

void MainWindow::fillWaitingTable() {
    waitingTable->setRowCount(0);
    QString eventId = selectedEventId(waitingEventCombo);
    if (eventId.isEmpty()) return;

    DynamicArray<Booking*> list;   // already in FIFO order
    system.getWaitingList(eventId.toStdString(), list);
    for (int i = 0; i < list.size(); ++i) {
        const Booking* b = list[i];
        int row = waitingTable->rowCount();
        waitingTable->insertRow(row);
        setCell(waitingTable, row, 0, QString::number(i + 1));
        setCell(waitingTable, row, 1, toQ(b->getBookingId()));
        setCell(waitingTable, row, 2, toQ(b->getCustomer().getId()));
        setCell(waitingTable, row, 3, toQ(b->getCustomer().getName()));
        setCell(waitingTable, row, 4, toQ(b->getCustomer().getPhone()));
    }
}
