#ifndef EXCHANGE_H
#define EXCHANGE_H
#include "matching-engine.h"
#include "order.h"
class Exchange
{
    private:
    MatchingEngine& engine;
    public:
    bool cancelOrder(OrderId id);
    Exchange(MatchingEngine& engine) : engine(engine)
    {
    }
    OrderResult submitOrder(Order order);

    Price getBestBid(const std::string& ticker) const;
    Price getBestAsk(const std::string& ticker) const;
    Price getSpread(const std::string& ticker) const;
    Price getLastTradedPrice(const std::string& ticker) const;
};
#endif