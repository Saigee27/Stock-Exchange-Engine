#include "exchange.h"
#include "matching-engine.h"

OrderResult Exchange::submitOrder(Order order)
{
    return engine.processOrder(order);
}

bool Exchange::cancelOrder(OrderId id)
{
    return engine.cancelOrder(id);
}


Price Exchange::getBestBid(const std::string& ticker) const
{
    return engine.getBestBid(ticker);
}

Price Exchange::getBestAsk(const std::string& ticker) const
{
    return engine.getBestAsk(ticker);
}

Price Exchange::getSpread(const std::string& ticker) const
{
    return engine.getSpread(ticker);
}

Price Exchange::getLastTradedPrice(const std::string& ticker) const
{
    return engine.getLastTradedPrice(ticker);
}