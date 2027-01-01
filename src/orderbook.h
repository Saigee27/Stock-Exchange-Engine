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
#include <limits>
#include <cstddef>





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
        std::uint64_t nextSequence = 1;
        bool sequenceExhausted = false;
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

    std::uint64_t initialSequence = 1;

    public:

    OrderBook(std::uint64_t firstSequence = 1) : initialSequence(firstSequence) {}

    bool containsOrder(OrderId id) const
    {
        return orderIndex.find(id) != orderIndex.end();
    }

    bool isConsistent() const
    {
        for (const auto& entry : books)
        {
            const std::string& ticker = entry.first;
            const TickerBook& currentbook = entry.second;

            for(const auto& level : currentbook.BuyOrders)
            {
                Price price = level.first;

                for(auto orderIt = level.second.begin(); orderIt!=level.second.end(); orderIt++)
                {
                    OrderId id = orderIt->id;
                    auto indexIt = orderIndex.find(id);
                    
                    if(indexIt == orderIndex.end())
                    {
                        return false;
                        
                    }
                    const OrderLocation& location = indexIt->second;
                    
                    if(location.ticker != ticker ||
                        location.price != price ||
                        location.side != Orderside::BUY ||
                        location.position != orderIt)
                        {
                            return false;
                        }

                    
                }
            }
        }


        for(const auto& entry : books)
        {
            const std::string& ticker = entry.first;
            const TickerBook& currentbook = entry.second;
            for(const auto& level : currentbook.SellOrders)
            {
                Price price = level.first;

                for(auto orderIt=level.second.begin(); orderIt!=level.second.end(); orderIt++)
                {
                    OrderId id = orderIt->id;
                    auto indexIt = orderIndex.find(id);

                    if(indexIt == orderIndex.end())
                    {
                        return false;
                    }

                    const OrderLocation& location = indexIt->second;

                    if(location.ticker != ticker ||
                        location.price != price ||
                        location.side != Orderside::SELL ||
                        location.position != orderIt)
                        {
                            return false;
                        }
                }
            }
        }

        std::size_t totalOrders = totalBidCount() + totalAskCount();

        return totalOrders == orderIndex.size();
    }
    
    bool addBuyOrders(Order order)
    {
        if(containsOrder(order.id))
        {
            return false;
        }

        auto result = books.emplace(
            order.ticker,
            TickerBook{BuySide{}, SellSide{}, initialSequence, false}
        );

        TickerBook& currentbook = result.first->second;

        if(currentbook.sequenceExhausted)
        {
            return false;
        }

        order.sequence = currentbook.nextSequence;

        if(currentbook.nextSequence == std::numeric_limits<std::uint64_t>::max())
        {
            currentbook.sequenceExhausted = true;
        }

        else
        {
            currentbook.nextSequence++;
        }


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

        auto result = books.emplace(
            order.ticker,
            TickerBook{BuySide{}, SellSide{}, initialSequence, false}
        );

        TickerBook& currentbook = result.first->second;

        if(currentbook.sequenceExhausted)
        {
            return false;
        }

        order.sequence = currentbook.nextSequence;

        if(currentbook.nextSequence == std::numeric_limits<std::uint64_t>::max())
        {
            currentbook.sequenceExhausted = true;
        }
        else 
        {
            currentbook.nextSequence++;
        }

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

    std::size_t bidcount(const std::string& ticker) const
    {
        auto it = books.find(ticker);

        if(it == books.end())
        {
            return 0;
        }

        std::size_t count = 0;

        for(const auto& level : it->second.BuyOrders)
        {
            count += level.second.size();
        }

        return count;
    }

    std::size_t askcount(const std::string& ticker) const
    {
        auto it = books.find(ticker);

        if(it == books.end())
        {
            return 0;
        }

        std::size_t count = 0;

        for(const auto& level : it->second.SellOrders)
        {
            count += level.second.size();
        }

        return count;
    }

    std::size_t totalBidCount() const
    {
        std::size_t count = 0;

        for(const auto& entry : books)
        {
            for(const auto& level : entry.second.BuyOrders)
            {
                count += level.second.size();
            }
        }

        return count;
    }

    std::size_t totalAskCount() const
    {
        std::size_t count = 0;

        for(const auto& entry : books)
        {
            for(const auto& level : entry.second.SellOrders)
            {
                count += level.second.size();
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