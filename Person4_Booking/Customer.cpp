#include "Customer.h"
using namespace std;

Customer::Customer() {}

Customer::Customer(const string& id, const string& name, const string& phone)
    : customerId(id), name(name), phone(phone) {}

const string& Customer::getId() const { return customerId; }
const string& Customer::getName() const { return name; }
const string& Customer::getPhone() const { return phone; }
