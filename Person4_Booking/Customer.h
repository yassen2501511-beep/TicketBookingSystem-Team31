#ifndef CUSTOMER_H
#define CUSTOMER_H

#include <string>

class Customer
{
private:
    std::string customerId;
    std::string name;
    std::string phone;

public:
    Customer();
    Customer(std::string id, std::string name, std::string phone);

    std::string getId() const;
    std::string getName() const;
    std::string getPhone() const;
};

#endif
