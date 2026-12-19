#ifndef CUSTOMER_H
#define CUSTOMER_H

#include <string>

// A customer is fixed once created, so there are getters but no setters.
class Customer
{
private:
    std::string customerId;
    std::string name;
    std::string phone;

public:
    Customer();
    Customer(const std::string& id, const std::string& name, const std::string& phone);

    // Return by const reference so reading a field does not copy the string.
    const std::string& getId() const;
    const std::string& getName() const;
    const std::string& getPhone() const;
};

#endif
