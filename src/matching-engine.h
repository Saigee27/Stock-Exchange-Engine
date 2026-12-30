#ifndef MATCHINGENGINE_H
#define MATCHINGENGINE_H
#include "orderbook.h"
#include "order.h"
#include "trade.h"
#include <algorithm>
#include <vector>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <string>
#include <limits>


enum class OrderStatus
    {
        ACCEPTED,
        REJECTED_INVALID,
        REJECTED_ID_EXHAUSTED
    };

    struct OrderResult
    {
        OrderStatus status;
        OrderId orderId = 0;
    };



class MatchingEngine
{
    private:
    OrderBook& book;
    std::vector<Trade> tradeHistory;
    OrderId nextOrderId = 1;
    bool orderIdExhausted = false;


    public:
    MatchingEngine(OrderBook& book, OrderId firstOrderId = 1) : book(book), nextOrderId(firstOrderId) {}

    Price getBestBid(const std::string& ticker) const
    {
        return book.getBestBid(ticker);
    }

    Price getBestAsk(const std::string& ticker) const
    {
        return book.getBestAsk(ticker);
    }

    Price getSpread(const std::string& ticker) const
    {
        return book.getSpread(ticker);
    }

    bool cancelOrder(OrderId id)
    {
        return book.cancelOrder(id);
    }
    

    OrderResult processOrder(Order order)
    {
        if (!order.isValid())
        {
            return {OrderStatus::REJECTED_INVALID,0};
        }

        if(orderIdExhausted)
        {
            return {OrderStatus::REJECTED_ID_EXHAUSTED,0};
        }

        order.id = nextOrderId;

        if(nextOrderId == std::numeric_limits<OrderId>::max())
        {
            orderIdExhausted = true;
        }

        else 
        {
            nextOrderId++;
        }

        if(order.type == OrderType::MARKET)
        {
            executeMarketOrder(order);
            return {OrderStatus::ACCEPTED,order.id};
        }

        
        bool inserted = false;

        if(order.side == Orderside::BUY)
        {
            inserted = book.addBuyOrders(order);
        }

        else if(order.side == Orderside::SELL)
        {
            inserted = book.addSellOrders(order);
        }

        if(!inserted)
        {
            return {OrderStatus::REJECTED_INVALID,0};
        }


        matchOrders(order.ticker);

        if(order.timeInForce == TimeInForce::IOC)
        {
            book.cancelOrder(order.id);
        }

        return {OrderStatus::ACCEPTED,order.id};
    }

    bool canMatch(const std::string& ticker)
        {
           auto& buy = book.buyOrders(ticker);
           auto& sell = book.sellOrders(ticker);

           if(buy.empty() || sell.empty())
           {
            return false;
           }

           return buy.begin()->first >= sell.begin()->first;
        }


void executeMarketOrder(Order& order)
{
    while(order.quantity>0)
    {
        if(order.side==Orderside::BUY)
        {
            auto& opposite = book.sellOrders(order.ticker);

            if(opposite.empty())
            {
                break;
            }

            Order& resting = opposite.begin()->second.front();
            
            Trade trade;

            trade.ticker = order.ticker;
            trade.price = resting.price;
            trade.buyOrderId = order.id;
            trade.sellOrderId = resting.id;
            trade.quantity = std::min(resting.quantity, order.quantity);
            trade.timestamp = std::chrono::system_clock::now();

            order.quantity -= trade.quantity;
            resting.quantity -= trade.quantity;

            tradeHistory.push_back(trade);

            if(resting.quantity==0)
            {
                book.cancelOrder(resting.id);
            }
        }
        else
        {
            auto& opposite = book.buyOrders(order.ticker);

            if (opposite.empty())
            {
                break;
            }

            Order& resting = opposite.begin()->second.front();

            Trade trade;

            trade.ticker = order.ticker;
            trade.buyOrderId = resting.id;
            trade.sellOrderId = order.id;
            trade.price = resting.price;
            trade.quantity = std::min(resting.quantity, order.quantity);
            trade.timestamp = std::chrono::system_clock::now();

            order.quantity -= trade.quantity;
            resting.quantity -= trade.quantity;

            tradeHistory.push_back(trade);

            if(resting.quantity==0)
            {
                book.cancelOrder(resting.id);
            }
        }
    }
}

    

Trade ExecuteTrade(const std::string& ticker)
    {
        auto& buys = book.buyOrders(ticker);
        auto& sells = book.sellOrders(ticker);

        auto& buylevel = buys.begin()->second;
        auto& selllevel = sells.begin()->second;

        Order& buy = buylevel.front();
        Order& sell = selllevel.front();

        Trade trade;

        trade.ticker = ticker;
        trade.buyOrderId = buy.id;
        trade.sellOrderId = sell.id;

        trade.price = (buy.sequence < sell.sequence) ? buy.price : sell.price;
        trade.quantity = std::min(buy.quantity, sell.quantity);
        trade.timestamp = std::chrono::system_clock::now();

        buy.quantity -= trade.quantity;
        sell.quantity -= trade.quantity;

        return trade;
    }


    void removeFilledOrders(const std::string& ticker)
    {
        auto& buys = book.buyOrders(ticker);
        auto& sells = book.sellOrders(ticker);

        if(!buys.empty())
        {
            Order& buy = buys.begin()->second.front();

            if(buy.quantity==0)
            {
                book.cancelOrder(buy.id);
            }
        }
        if(!sells.empty())
        {
            Order& sell = sells.begin()->second.front();

            if(sell.quantity==0)
            {
                book.cancelOrder(sell.id);
            }
        }
    }

    void matchOrders(const std::string& ticker)
    {
        while(canMatch(ticker))
        {
            Trade trade = ExecuteTrade(ticker);
            tradeHistory.push_back(trade);
            removeFilledOrders(ticker);
        }
    }

    const std::vector<Trade>& trades() const
    {
        return tradeHistory;
    }

    Price getLastTradedPrice(const std::string& ticker) const
    {
        for (auto it = tradeHistory.rbegin();
                it != tradeHistory.rend();
                    ++it)
        {
            if(it->ticker==ticker)
            {
                return it->price;
            }
        }

        return 0;
    }

    void showTradeHistory()
    {
        std::cout << "\nTRADE HISTORY\n";
        for(const Trade& trade : tradeHistory)
        {
            std::time_t time = std::chrono::system_clock::to_time_t(trade.timestamp);
            std::tm* localTime = std::localtime(&time);
            std::cout << trade.ticker
                        << " | Rs." << std::fixed << std::setprecision(2)<< static_cast<double>(trade.price) / 100.0
                        << " | Qty: " << trade.quantity
                        << " | "
                        << std::put_time(localTime, "%d-%m-%Y %H:%M:%S")
                        << "\n";
        }
    }

};
#endif