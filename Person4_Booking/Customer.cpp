#include "Customer.h"
using namespace std;

Customer::Customer()
{
    customerId = "";
    name = "";
    phone = "";
}

Customer::Customer(string id, string name, string phone)
{
    customerId = id;
    this->name = name;
    this->phone = phone;
}

string Customer::getId() const
{
    return customerId;
}

string Customer::getName() const
{
    return name;
}

string Customer::getPhone() const
{
    return phone;
}
