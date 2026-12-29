#ifndef COMPANY_H
#define COMPANY_H
#include "order.h"
#include <iostream>

class Company
{
    public:
    std::string ticker;
    std::string name;
    std::string sector;

    Price price = 0;
    Price open = 0;
    Price high = 0;
    Price low = 0;
    int volume;
};
#endif