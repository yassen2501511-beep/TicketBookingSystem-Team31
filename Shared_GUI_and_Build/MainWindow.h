#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "TicketSystem.h"

class QTabWidget;
class QLineEdit;
class QComboBox;
class QTableWidget;
class QLabel;

// The GUI only collects input and shows output.
// ALL business logic is done by TicketSystem.
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

private slots:
    void onAddEvent();
    void onBookTicket();
    void onCancelConfirmed();
    void onCancelWaiting();
    void onSearch();
    void fillConfirmedTable();
    void fillWaitingTable();

private:
    TicketSystem system;   // the actual application logic

    QTabWidget* tabs;

    // Add Event page
    QLineEdit* eventIdEdit;
    QLineEdit* eventNameEdit;
    QLineEdit* eventDateEdit;
    QLineEdit* eventCapacityEdit;

    // Display Events page
    QTableWidget* eventsTable;

    // Book Ticket page
    QComboBox* bookEventCombo;
    QLineEdit* bookCustomerIdEdit;
    QLineEdit* bookNameEdit;
    QLineEdit* bookPhoneEdit;

    // Cancel Confirmed page
    QComboBox* cancelConfirmedEventCombo;
    QLineEdit* cancelConfirmedCustomerEdit;

    // Cancel Waiting page
    QComboBox* cancelWaitingEventCombo;
    QLineEdit* cancelWaitingCustomerEdit;

    // Search page
    QComboBox* searchTypeCombo;
    QLineEdit* searchEdit;
    QTableWidget* searchTable;

    // Confirmed bookings page
    QComboBox* confirmedEventCombo;
    QTableWidget* confirmedTable;

    // Waiting list page
    QComboBox* waitingEventCombo;
    QTableWidget* waitingTable;

    // page builders
    QWidget* createAddEventPage();
    QWidget* createDisplayEventsPage();
    QWidget* createBookTicketPage();
    QWidget* createCancelConfirmedPage();
    QWidget* createCancelWaitingPage();
    QWidget* createSearchPage();
    QWidget* createConfirmedPage();
    QWidget* createWaitingPage();

    // helpers
    void refreshAll();
    void fillEventsTable();
    void populateCombo(QComboBox* combo);
    QString selectedEventId(QComboBox* combo);
    void showResult(const OperationResult& result);
    void saveData();   // write everything to the data file
};

#endif // MAINWINDOW_H
