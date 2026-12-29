#ifndef ORDERBOOK_H
#define ORDERBOOK_H
#include <iostream>
#include <vector>
#include "order.h"
#include <algorithm>
#include <chrono>
#include <unordered_map>
#include <string>
#include <functional>
#include <map>
#include <list>
#include <iterator>



class OrderBook
{
    private:
    using OrderQueue = std::list<Order>;

    using BuySide = std::map<Price , OrderQueue, std::greater<Price>>;

    using SellSide = std::map<Price, OrderQueue>;

    struct TickerBook
    {
        BuySide BuyOrders;
        SellSide SellOrders;
        int nextSequence = 1;
    };

    struct OrderLocation
    {
        std::string ticker;
        Price price;
        Orderside side;
        OrderQueue::iterator position;
    };

    std::unordered_map<std::string, TickerBook> books;
    std::unordered_map<OrderId, OrderLocation> orderIndex;

    public:


    bool containsOrder(OrderId id) const
    {
        return orderIndex.find(id) != orderIndex.end();
    }

    bool isConsistent() const
    {
        
    }
    
    bool addBuyOrders(Order order)
    {
        if(containsOrder(order.id))
        {
            return false;
        }
        TickerBook& currentbook = books[order.ticker];
        order.sequence = currentbook.nextSequence++;
        order.timestamp = std::chrono::system_clock::now();

        auto& level = currentbook.BuyOrders[order.price];
        level.push_back(order);

        auto position = std::prev(level.end());

        orderIndex.emplace(order.id, OrderLocation{
            order.ticker,
            order.price,
            Orderside::BUY,
            position
        });
        return true;
    }


    bool addSellOrders(Order order)
    {
        if(containsOrder(order.id))
        {
            return false;
        }

        TickerBook& currentbook = books[order.ticker];
        order.sequence = currentbook.nextSequence++;
        order.timestamp = std::chrono::system_clock::now();

        auto& level = currentbook.SellOrders[order.price];
        level.push_back(order);
        
        auto position = std::prev(level.end());

        orderIndex.emplace(order.id, OrderLocation{
            order.ticker,
            order.price,
            Orderside::SELL,
            position
        });
        return true;
    }

    BuySide& buyOrders(const std::string& ticker)
    {
        return books[ticker].BuyOrders;
    }

    SellSide& sellOrders(const std::string& ticker)
    {
        return books[ticker].SellOrders;
    }



    Price getBestBid(const std::string& ticker) const
    {
        auto it = books.find(ticker);

        if(it==books.end() || it->second.BuyOrders.empty())
        {
            return 0;
        }

        return it->second.BuyOrders.begin()->first;
    }

    Price getBestAsk(const std::string& ticker) const
    {
        auto it = books.find(ticker);
        if(it==books.end() || it->second.SellOrders.empty())
        {
            return 0;
        }

        return it->second.SellOrders.begin()->first;
    }

    Price getSpread(const std::string& ticker) const
    {
        Price bestBid = getBestBid(ticker);
        Price bestAsk = getBestAsk(ticker);

        if(bestAsk==0 || bestBid==0)
        {
            return 0;
        }

        return bestAsk - bestBid;
    }

    int bidcount(const std::string& ticker) const
    {
        auto it = books.find(ticker);

        if(it==books.end())
        {
            return 0;
        }

        int count = 0;

        for(const auto& level : it->second.BuyOrders)
        {
            count += static_cast<int>(level.second.size());
        }

        return count;
    }

    int askcount(const std::string& ticker) const
    {
        auto it = books.find(ticker);

        if(it==books.end())
        {
            return 0;
        }

        int count = 0;

        for(const auto& level : it->second.SellOrders)
        {
            count += static_cast<int>(level.second.size());
        }

        return count;
    }

    int totalBidCount() const
    {
        int count = 0;

        for(const auto& entry : books)
        {
            for(const auto& level : entry.second.BuyOrders)
            {
                count+=static_cast<int>(level.second.size());
            }
        }

        return count;
    }

    int totalAskCount() const
    {
        int count = 0;

        for(const auto& entry : books)
        {
            for(const auto& level : entry.second.SellOrders)
            {
                count+=static_cast<int>(level.second.size());
            }
        }
        return count;
    }

    bool cancelOrder(OrderId id)
    {
        auto it = orderIndex.find(id);

        if(it==orderIndex.end())
        {
            return false;
        }

        OrderLocation location = it->second;

        TickerBook& currentbook = books.at(location.ticker);

        if(location.side==Orderside::BUY)
        {
            auto level = currentbook.BuyOrders.find(location.price);
            level->second.erase(location.position);
            if(level->second.empty())
            {
                currentbook.BuyOrders.erase(level);
            }
        }
        else
        {
            auto level = currentbook.SellOrders.find(location.price);
            level->second.erase(location.position);
            if(level->second.empty())
            {
                currentbook.SellOrders.erase(level);
            }
        }
        orderIndex.erase(it);

        return true;
    }
    
};

#endif