#ifndef ORDER_H
#define ORDER_H
#include <iostream>
#include <chrono>
#include <cstdint>
#include <string>


using OrderId = unsigned long long; 
using Price = long long; 

enum class OrderType {
    LIMIT,
    MARKET
};


enum class TimeInForce{
    GTC,
    IOC
};


enum class Orderside
{
    BUY,
    SELL
};
class Order
{
    public:
    OrderId id = 0;
    std::string ticker;
    Orderside side;
    Price price = 0;
    int quantity = 0;
    std::uint64_t sequence = 0;
    std::chrono::system_clock::time_point timestamp;
    TimeInForce timeInForce = TimeInForce::GTC;
    bool isValid() const
    {
        if(ticker.empty() || quantity<=0)
        {
            return false;
        }
        if(side != Orderside::BUY && side != Orderside::SELL)
        {
            return false;
        }

        if(type != OrderType::LIMIT && type != OrderType::MARKET)
        {
            return false;
        }
        if(timeInForce != TimeInForce::GTC && timeInForce != TimeInForce::IOC)
        {
            return false;
        }

        if(type==OrderType::LIMIT && price<=0)
        {
            return false;
        }
        return true;
    }
    OrderType type = OrderType::LIMIT;
};
#endif