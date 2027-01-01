
#include "../src/matching-engine.h"
#include "../src/exchange.h"
#include "../src/simulator.h"
#include "../src/order.h"
#include <iostream>
#include <string>
#include <cassert>
#include <limits>

using namespace std;

int passed = 0;
int failed = 0;

// Helper function to check test results
void check(bool condition, const std::string& name)
{
    if (condition)
    {
        cout << "[PASS] " << name << '\n';
        passed++;
    }
    else
    {
        cout << "[FAIL] " << name << '\n';
        failed++;
    }
}

// Helper function to create orders
Order makeOrder(
    string ticker,
    Orderside side,
    Price price,
    int quantity,
    OrderType type = OrderType::LIMIT,
    TimeInForce tif = TimeInForce::GTC
)
{
    Order order;
    order.ticker = ticker;
    order.quantity = quantity;
    order.side = side;
    order.price = price * 100;
    order.type = type;
    order.timeInForce = tif;

    return order;
}

void testMarketOrderCreation(){
    Order order = makeOrder("TATA",
        Orderside::BUY,
        0,
        10,
        OrderType::MARKET);

    
        check(order.type == OrderType::MARKET, "Market order creation");
}


void testMarketOrderValidation()
{
    Order order = makeOrder(
        "TATA",
        Orderside::BUY,
        0,
        10,
        OrderType::MARKET
    );

    check(order.isValid(), "Market order valid without price");
}



int main()
{

    testMarketOrderCreation();
    testMarketOrderValidation();


    

    // TEST 1: Partial fill
    {
        OrderBook book;
        MatchingEngine engine(book);

        engine.processOrder(makeOrder("TATA", Orderside::BUY, 110, 10));
        engine.processOrder(makeOrder("TATA", Orderside::SELL, 100, 4));

        check(book.bidcount("TATA") == 1 &&
              book.askcount("TATA") == 0 &&
              book.buyOrders("TATA").begin()->second.front().quantity == 6,
              "Partial fill: BUY 10, SELL 4");
    }

    // TEST 2: Fully filled orders
    {
        OrderBook book;
        MatchingEngine engine(book);

        engine.processOrder(makeOrder("TATA", Orderside::BUY, 110, 5));
        engine.processOrder(makeOrder("TATA", Orderside::SELL, 100, 5));

        check(book.bidcount("TATA") == 0 &&
              book.askcount("TATA") == 0,
              "Both orders fully filled");

        check(engine.trades().size() == 1 &&
              engine.trades()[0].buyOrderId != 0 &&
              engine.trades()[0].sellOrderId != 0,
              "Trade records both order IDs");
    }

    // TEST 3: Different tickers must not match
    {
        OrderBook book;
        MatchingEngine engine(book);

        engine.processOrder(makeOrder("TATA", Orderside::BUY, 120, 10));
        engine.processOrder(makeOrder("RELIANCE", Orderside::SELL, 100, 10));

        check(book.bidcount("TATA") == 1 &&
              book.askcount("RELIANCE") == 1,
              "Different tickers do not match");
    }

    // TEST 4: Non-crossing prices
    {
        OrderBook book;
        MatchingEngine engine(book);

        engine.processOrder(makeOrder("TATA", Orderside::BUY, 100, 10));
        engine.processOrder(makeOrder("TATA", Orderside::SELL, 105, 10));

        check(book.bidcount("TATA") == 1 &&
              book.askcount("TATA") == 1,
              "Non-crossing prices do not match");
    }

    // TEST 5: Invalid order rejected
    {
        OrderBook book;
        MatchingEngine engine(book);

        engine.processOrder(makeOrder("TATA", Orderside::BUY, 100, -5));

        check(book.bidcount("TATA") == 0,
              "Negative quantity rejected");
    }

    // TEST 6: Incoming SELL trades at resting BUY price
    {
        OrderBook book;
        MatchingEngine engine(book);

        engine.processOrder(makeOrder("TATA", Orderside::BUY, 110, 5));
        engine.processOrder(makeOrder("TATA", Orderside::SELL, 100, 5));

        check(engine.trades().size() == 1 &&
              engine.trades()[0].price == 11000,
              "Trade executes at resting BUY price");
    }

    // TEST 7: Incoming BUY trades at resting SELL price
    {
        OrderBook book;
        MatchingEngine engine(book);

        engine.processOrder(makeOrder("TATA", Orderside::SELL, 100, 5));
        engine.processOrder(makeOrder("TATA", Orderside::BUY, 110, 5));

        check(engine.trades().size() == 1 &&
              engine.trades()[0].price == 10000,
              "Trade executes at resting SELL price");
    }

    // TEST 8: Same-price orders follow time priority
    {
        OrderBook book;
        MatchingEngine engine(book);

        engine.processOrder(makeOrder("TATA", Orderside::SELL, 100, 3));
        engine.processOrder(makeOrder("TATA", Orderside::SELL, 100, 5));
        engine.processOrder(makeOrder("TATA", Orderside::BUY, 100, 4));

        check(engine.trades().size() == 2 &&
              engine.trades()[0].sellOrderId == 1 &&
              engine.trades()[0].quantity == 3 &&
              engine.trades()[1].sellOrderId == 2 &&
              engine.trades()[1].quantity == 1,
              "Same-price orders follow time priority");
    }

    // TEST 9: One incoming order sweeps multiple price levels
    {
        OrderBook book;
        MatchingEngine engine(book);

        engine.processOrder(makeOrder("TATA", Orderside::SELL, 100, 3));
        engine.processOrder(makeOrder("TATA", Orderside::SELL, 105, 4));
        engine.processOrder(makeOrder("TATA", Orderside::BUY, 110, 6));

        check(engine.trades().size() == 2 &&
              engine.trades()[0].price == 10000 &&
              engine.trades()[0].quantity == 3 &&
              engine.trades()[1].price == 10500 &&
              engine.trades()[1].quantity == 3 &&
              book.askcount("TATA") == 1,
              "Incoming BUY matches across multiple price levels");
    }

    // TEST 10: Successful cancellation
    {
        OrderBook book;
        MatchingEngine engine(book);

        OrderResult result = engine.processOrder(
            makeOrder("TATA", Orderside::BUY, 90, 10)
        );

        bool cancelled = engine.cancelOrder(result.orderId);

        check(cancelled && book.bidcount("TATA") == 0,
              "Successfully cancel a resting BUY order");
    }

    // TEST 11: Repeated cancellation
    {
        OrderBook book;
        MatchingEngine engine(book);

        OrderResult result = engine.processOrder(
            makeOrder("TATA", Orderside::BUY, 90, 10)
        );

        engine.cancelOrder(result.orderId);

        check(!engine.cancelOrder(result.orderId),
              "Reject cancellation of an already cancelled order");
    }

    // TEST 12: Unknown order ID
    {
        OrderBook book;
        MatchingEngine engine(book);

        check(!engine.cancelOrder(999),
              "Reject cancellation of an unknown order ID");
    }

    // TEST 13: Already-filled order
    {
        OrderBook book;
        MatchingEngine engine(book);

        OrderResult buy = engine.processOrder(
            makeOrder("TATA", Orderside::BUY, 110, 5)
        );

        engine.processOrder(
            makeOrder("TATA", Orderside::SELL, 100, 5)
        );

        check(!engine.cancelOrder(buy.orderId),
              "Reject cancellation of an already filled order");
    }

    // TEST 14: Best Bid
    {
        OrderBook book;
        MatchingEngine engine(book);
        Exchange exchange(engine);

        Order buy1 = makeOrder("TATA", Orderside::BUY, 100, 10);
        Order buy2 = makeOrder("TATA", Orderside::BUY, 110, 10);

        exchange.submitOrder(buy1);
        exchange.submitOrder(buy2);

        check(exchange.getBestBid("TATA") == 11000,
              "Best Bid");
    }

    // TEST 15: Best Ask
    {
        OrderBook book;
        MatchingEngine engine(book);
        Exchange exchange(engine);

        Order sell1 = makeOrder("TATA", Orderside::SELL, 120, 10);
        Order sell2 = makeOrder("TATA", Orderside::SELL, 115, 10);

        exchange.submitOrder(sell1);
        exchange.submitOrder(sell2);

        check(exchange.getBestAsk("TATA") == 11500,
              "Best Ask");
    }

    // TEST 16: Spread
    {
        OrderBook book;
        MatchingEngine engine(book);
        Exchange exchange(engine);

        Order buy = makeOrder("TATA", Orderside::BUY, 110, 10);
        Order sell = makeOrder("TATA", Orderside::SELL, 115, 10);

        exchange.submitOrder(buy);
        exchange.submitOrder(sell);

        check(exchange.getSpread("TATA") == 500,
              "Spread");
    }

    // TEST 17: Ticker Isolation
    {
        OrderBook book;
        MatchingEngine engine(book);
        Exchange exchange(engine);

        Order tata = makeOrder("TATA", Orderside::BUY, 110, 10);
        Order reliance = makeOrder("RELIANCE", Orderside::BUY, 250, 10);

        exchange.submitOrder(tata);
        exchange.submitOrder(reliance);

        check(exchange.getBestBid("TATA") == 11000 &&
              exchange.getBestBid("RELIANCE") == 25000,
              "Ticker Isolation");
    }

    // TEST 18: Last Traded Price
    {
        OrderBook book;
        MatchingEngine engine(book);
        Exchange exchange(engine);

        Order buy1 = makeOrder("TATA", Orderside::BUY, 100, 10);
        Order sell1 = makeOrder("TATA", Orderside::SELL, 100, 10);

        Order buy2 = makeOrder("RELIANCE", Orderside::BUY, 250, 10);
        Order sell2 = makeOrder("RELIANCE", Orderside::SELL, 250, 10);

        Order buy3 = makeOrder("TATA", Orderside::BUY, 105, 10);
        Order sell3 = makeOrder("TATA", Orderside::SELL, 105, 10);

        exchange.submitOrder(buy1);
        exchange.submitOrder(sell1);

        exchange.submitOrder(buy2);
        exchange.submitOrder(sell2);

        exchange.submitOrder(buy3);
        exchange.submitOrder(sell3);

        check(exchange.getLastTradedPrice("TATA") == 10500 &&
              exchange.getLastTradedPrice("RELIANCE") == 25000 &&
              exchange.getLastTradedPrice("INFY") == 0,
              "Last Traded Price");
    }

   
    // TEST 20: Same seed produces identical orders
    {
        std::vector<std::string> tickers = {"TATA", "RELIANCE", "INFY"};

        Simulator sim1(tickers, 42);
        Simulator sim2(tickers, 42);

        bool identical = true;

        for (int i = 0; i < 10; i++)
        {
            Order a = sim1.generateOrder();
            Order b = sim2.generateOrder();

            if (a.ticker != b.ticker ||
                a.side != b.side ||
                a.price != b.price ||
                a.quantity != b.quantity)
            {
                identical = false;
                break;
            }
        }

        check(identical, "Same seed produces identical orders");
    }

    // TEST 21: Different seeds produce different sequences
    {
        std::vector<std::string> tickers = {"TATA", "RELIANCE", "INFY"};

        Simulator sim1(tickers, 42);
        Simulator sim2(tickers, 100);

        bool different = false;

        for (int i = 0; i < 10; i++)
        {
            Order a = sim1.generateOrder();
            Order b = sim2.generateOrder();

            if (a.ticker != b.ticker ||
                a.side != b.side ||
                a.price != b.price ||
                a.quantity != b.quantity)
            {
                different = true;
                break;
            }
        }

        check(different, "Different seeds produce different sequences");
    }

    // TEST 22: Generated orders are valid
    {
        std::vector<std::string> tickers = {"TATA", "RELIANCE", "INFY"};

        Simulator simulator(tickers, 42);

        bool allValid = true;

        for (int i = 0; i < 100; i++)
        {
            Order order = simulator.generateOrder();

            if (!order.isValid() ||
                (order.side != Orderside::BUY &&
                 order.side != Orderside::SELL))
            {
                allValid = false;
                break;
            }
        }

        check(allValid, "Generated orders are valid");
    }



    // TEST 23: Market BUY consumes cheapest SELL order
{
    OrderBook book;
    MatchingEngine engine(book);

    engine.processOrder(
        makeOrder("TATA", Orderside::SELL, 105, 5)
    );

    engine.processOrder(
        makeOrder("TATA", Orderside::SELL, 100, 5)
    );

    engine.processOrder(
        makeOrder("TATA", Orderside::BUY, 0, 7, OrderType::MARKET)
    );

    check(
        engine.trades().size() == 2 &&
        engine.trades()[0].price == 10000 &&
        engine.trades()[0].quantity == 5 &&
        engine.trades()[1].price == 10500 &&
        engine.trades()[1].quantity == 2 &&
        book.askcount("TATA") == 1 &&
        book.sellOrders("TATA").begin()->second.front().quantity == 3,
        "Market BUY consumes cheapest SELL orders first"
    );
}


    // TEST 24: Market SELL consumes highest BUY orders first
{
    OrderBook book;
    MatchingEngine engine(book);

    engine.processOrder(
        makeOrder("TATA", Orderside::BUY, 95, 5)
    );

    engine.processOrder(
        makeOrder("TATA", Orderside::BUY, 100, 5)
    );

    engine.processOrder(
        makeOrder("TATA", Orderside::SELL, 0, 7, OrderType::MARKET)
    );

    check(
        engine.trades().size() == 2 &&
        engine.trades()[0].price == 10000 &&
        engine.trades()[0].quantity == 5 &&
        engine.trades()[1].price == 9500 &&
        engine.trades()[1].quantity == 2 &&
        book.bidcount("TATA") == 1 &&
        book.buyOrders("TATA").begin()->second.front().quantity == 3,
        "Market SELL consumes highest BUY orders first"
    );
}

    // TEST 27: IOC partially fills and cancels remainder
{
    OrderBook book;
    MatchingEngine engine(book);

    engine.processOrder(
        makeOrder("TATA", Orderside::SELL, 100, 6)
    );

    engine.processOrder(
        makeOrder(
            "TATA", Orderside::BUY, 100, 10,
            OrderType::LIMIT, TimeInForce::IOC
        )
    );

    check(
        engine.trades().size() == 1 &&
        engine.trades()[0].quantity == 6 &&
        book.bidcount("TATA") == 0 &&
        book.askcount("TATA") == 0,
        "IOC partially fills and cancels unfilled quantity"
    );
}


    // TEST 28: IOC fully executes
{
    OrderBook book;
    MatchingEngine engine(book);

    engine.processOrder(
        makeOrder("TATA", Orderside::SELL, 100, 10)
    );

    engine.processOrder(
        makeOrder(
            "TATA", Orderside::BUY, 100, 10,
            OrderType::LIMIT, TimeInForce::IOC
        )
    );

    check(
        engine.trades().size() == 1 &&
        engine.trades()[0].quantity == 10 &&
        book.bidcount("TATA") == 0 &&
        book.askcount("TATA") == 0,
        "IOC fully executes without leaving resting orders"
    );
}


    // TEST 29: IOC cancels when no liquidity exists
{
    OrderBook book;
    MatchingEngine engine(book);

    engine.processOrder(
        makeOrder(
            "TATA", Orderside::BUY, 100, 10,
            OrderType::LIMIT, TimeInForce::IOC
        )
    );

    check(
        engine.trades().empty() &&
        book.bidcount("TATA") == 0 &&
        book.askcount("TATA") == 0,
        "IOC cancels entirely when no liquidity exists"
    );
}


    // TEST 30: Cancel middle order in a FIFO queue
    {
        OrderBook book;
        MatchingEngine engine(book);

        OrderResult first = engine.processOrder(
            makeOrder("TATA", Orderside::BUY, 100, 5)
        );

        OrderResult second = engine.processOrder(
            makeOrder("TATA", Orderside::BUY, 100, 5)
        );

        OrderResult third = engine.processOrder(
            makeOrder("TATA", Orderside::BUY, 100, 5)
        );

        engine.cancelOrder(second.orderId);

        auto& queue = book.buyOrders("TATA").begin()->second;

        check(
            queue.size() == 2 &&
            queue.front().id == first.orderId &&
            queue.back().id == third.orderId,
            "Cancel middle order while preserving FIFO"
        );
    }


    // TEST 31: Remove empty BUY price level
    {
        OrderBook book;
        MatchingEngine engine(book);

        engine.processOrder(
            makeOrder("TATA", Orderside::BUY, 100, 5)
        );

        OrderResult best = engine.processOrder(
            makeOrder("TATA", Orderside::BUY, 110, 5)
        );

        engine.cancelOrder(best.orderId);

        check(
            book.buyOrders("TATA").size() == 1 &&
            book.getBestBid("TATA") == 10000 &&
            book.bidcount("TATA") == 1,
            "Remove empty BUY price level after cancellation"
        );
    }


    // TEST 32: Remove empty SELL price level
    {
        OrderBook book;
        MatchingEngine engine(book);

        OrderResult first = engine.processOrder(
            makeOrder("TATA", Orderside::SELL, 100, 5)
        );

        engine.processOrder(
            makeOrder("TATA", Orderside::SELL, 105, 5)
        );

        engine.cancelOrder(first.orderId);

        check(
            book.sellOrders("TATA").size() == 1 &&
            book.getBestAsk("TATA") == 10500 &&
            book.askcount("TATA") == 1,
            "Remove empty SELL price level after cancellation"
        );
    }


    // TEST 33: Order counts across multiple price levels
    {
        OrderBook book;
        MatchingEngine engine(book);

        engine.processOrder(
            makeOrder("TATA", Orderside::BUY, 100, 5)
        );

        engine.processOrder(
            makeOrder("TATA", Orderside::BUY, 100, 5)
        );

        engine.processOrder(
            makeOrder("TATA", Orderside::BUY, 110, 5)
        );

        engine.processOrder(
            makeOrder("RELIANCE", Orderside::BUY, 200, 5)
        );

        check(
            book.bidcount("TATA") == 3 &&
            book.totalBidCount() == 4 &&
            book.buyOrders("TATA").size() == 2,
            "Order counts across multiple price levels"
        );
    }


{
    OrderBook book;
    MatchingEngine engine(book);

    Order sell = makeOrder("TATA", Orderside::SELL, 100, 5);
    sell.price = 10005;

    Order buy = makeOrder("TATA", Orderside::BUY, 100, 5);
    buy.price = 10005;

    engine.processOrder(sell);
    engine.processOrder(buy);

    check(
        engine.trades().size() == 1 &&
        engine.trades()[0].price == 10005,
        "Fractional price precision"
    );
}

// Invalid side
{
    Order order = makeOrder("TATA", Orderside::BUY, 100, 5);
    order.side = static_cast<Orderside>(99);

    check(!order.isValid(), "Reject invalid order side");
}

// Invalid order type
{
    Order order = makeOrder("TATA", Orderside::BUY, 100, 5);
    order.type = static_cast<OrderType>(99);

    check(!order.isValid(), "Reject invalid order type");
}

// Invalid time in force
{
    Order order = makeOrder("TATA", Orderside::BUY, 100, 5);
    order.timeInForce = static_cast<TimeInForce>(99);

    check(!order.isValid(), "Reject invalid time in force");
}

{
    OrderBook book;

    Order first = makeOrder("TATA", Orderside::BUY, 100, 5);
    first.id = 101;

    Order second = makeOrder("TATA", Orderside::SELL, 105, 5);
    second.id = 101;

    bool firstInserted = book.addBuyOrders(first);
    bool secondInserted = book.addSellOrders(second);

    check(
        firstInserted &&
        !secondInserted &&
        book.bidcount("TATA") == 1 &&
        book.askcount("TATA") == 0,
        "Reject duplicate order ID"
    );
}

{
    OrderBook book;

    Order buy = makeOrder("TATA", Orderside::BUY, 100, 5);
    buy.id = 101;

    Order sell = makeOrder("TATA", Orderside::SELL, 105, 5);
    sell.id = 102;

    book.addBuyOrders(buy);
    book.addSellOrders(sell);

    check(
        book.isConsistent(),
        "OrderBook and OrderIndex remain consistent"
    );
}

{
    OrderBook book;

    Order buy = makeOrder("TATA", Orderside::BUY, 100, 5);
    buy.id = 201;

    Order sell = makeOrder("TATA", Orderside::SELL, 105, 5);
    sell.id = 202;

    book.addBuyOrders(buy);
    book.addSellOrders(sell);

    book.cancelOrder(201);

    check(
        book.isConsistent(),
        "OrderBook remains consistent after cancellation"
    );
}

{
    OrderBook book;
    MatchingEngine engine(book);

    Order sell = makeOrder("TATA", Orderside::SELL, 100, 5);
    Order buy = makeOrder("TATA", Orderside::BUY, 100, 5);

    engine.processOrder(sell);
    engine.processOrder(buy);

    check(
        book.isConsistent() &&
        book.totalBidCount() == 0 &&
        book.totalAskCount() == 0,
        "OrderBook remains consistent after complete execution"
    );
}

{
    OrderBook book;
    MatchingEngine engine(book);

    Order sell = makeOrder("TATA", Orderside::SELL, 100, 10);
    Order buy = makeOrder("TATA", Orderside::BUY, 100, 4);

    engine.processOrder(sell);
    engine.processOrder(buy);

    check(
        book.isConsistent() &&
        book.totalAskCount() == 1 &&
        book.totalBidCount() == 0 &&
        book.sellOrders("TATA").begin()->second.front().quantity == 6,
        "OrderBook remains consistent after partial execution"
    );
}

{
    OrderBook book;
    MatchingEngine engine(book);

    Order sell = makeOrder("TATA", Orderside::SELL, 100, 5);
    engine.processOrder(sell);

    Order buy = makeOrder("TATA", Orderside::BUY, 100, 10);
    buy.timeInForce = TimeInForce::IOC;

    engine.processOrder(buy);

    check(
        book.isConsistent() &&
        book.totalBidCount() == 0 &&
        book.totalAskCount() == 0,
        "OrderBook remains consistent after partial IOC execution"
    );
}


    {
    OrderBook book;
    MatchingEngine engine(book, std::numeric_limits<OrderId>::max());

    Order first = makeOrder("TATA", Orderside::BUY, 100, 5);
    OrderResult firstResult = engine.processOrder(first);

    Order second = makeOrder("TATA", Orderside::BUY, 99, 5);
    OrderResult secondResult = engine.processOrder(second);

    check(
        firstResult.status == OrderStatus::ACCEPTED &&
        firstResult.orderId == std::numeric_limits<OrderId>::max() &&
        secondResult.status == OrderStatus::REJECTED_ID_EXHAUSTED &&
        secondResult.orderId == 0,
        "Order ID exhaustion does not wrap or reuse IDs"
    );
}


    {
    OrderBook book(std::numeric_limits<std::uint64_t>::max() - 1);

    Order first = makeOrder("TATA", Orderside::BUY, 100, 5);
    first.id = 1;

    Order second = makeOrder("TATA", Orderside::SELL, 105, 5);
    second.id = 2;

    Order third = makeOrder("TATA", Orderside::BUY, 99, 5);
    third.id = 3;

    bool firstInserted = book.addBuyOrders(first);
    bool secondInserted = book.addSellOrders(second);
    bool thirdInserted = book.addBuyOrders(third);

    check(
        firstInserted &&
        secondInserted &&
        !thirdInserted &&
        book.bidcount("TATA") == 1 &&
        book.askcount("TATA") == 1 &&
        book.isConsistent(),
        "Sequence exhaustion prevents wraparound across BUY and SELL"
    );
}


    {
    OrderBook book;
    MatchingEngine engine(book);

    Order order = makeOrder("TATA", Orderside::BUY, 100, 0);

    OrderResult result = engine.processOrder(order);

    check(
        result.status == OrderStatus::REJECTED_INVALID &&
        book.bidcount("TATA") == 0,
        "Reject zero quantity"
    );
}


{
    OrderBook book;
    MatchingEngine engine(book);

    int maxQuantity = std::numeric_limits<int>::max();

    OrderResult sell = engine.processOrder(
        makeOrder("TATA", Orderside::SELL, 100, maxQuantity)
    );

    OrderResult buy = engine.processOrder(
        makeOrder("TATA", Orderside::BUY, 100, maxQuantity)
    );

    check(
        sell.status == OrderStatus::ACCEPTED &&
        buy.status == OrderStatus::ACCEPTED &&
        engine.trades().size() == 1 &&
        engine.trades()[0].quantity == maxQuantity &&
        book.isConsistent() &&
        book.totalBidCount() == 0 &&
        book.totalAskCount() == 0,
        "Maximum integer quantity matches safely"
    );
}


{
    OrderBook book;
    MatchingEngine engine(book);

    Order order = makeOrder("TATA", Orderside::BUY, 100, 0);
    order.price = 0;

    OrderResult result = engine.processOrder(order);

    check(
        result.status == OrderStatus::REJECTED_INVALID &&
        book.bidcount("TATA") == 0,
        "Reject zero LIMIT price"
    );
}





{
    OrderBook book;
    MatchingEngine engine(book);

    Order order = makeOrder("TATA", Orderside::BUY, 100, 5);
    order.price = -1;

    OrderResult result = engine.processOrder(order);

    check(
        result.status == OrderStatus::REJECTED_INVALID &&
        book.bidcount("TATA") == 0,
        "Reject negative LIMIT price"
    );
}


{
    OrderBook book;
    MatchingEngine engine(book);

    Order order = makeOrder("TATA", Orderside::BUY, 100, 5);
    order.price = std::numeric_limits<Price>::max();

    OrderResult result = engine.processOrder(order);

    check(
        result.status == OrderStatus::ACCEPTED &&
        book.bidcount("TATA") == 1 &&
        book.getBestBid("TATA") == std::numeric_limits<Price>::max() &&
        book.isConsistent(),
        "Accept maximum representable LIMIT price"
    );
}


{
    OrderBook book;
    MatchingEngine engine(book);

    Price maxPrice = std::numeric_limits<Price>::max();

    Order sell = makeOrder("TATA", Orderside::SELL, 100, 5);
    sell.price = maxPrice;

    Order buy = makeOrder("TATA", Orderside::BUY, 100, 5);
    buy.price = maxPrice;

    OrderResult sellResult = engine.processOrder(sell);
    OrderResult buyResult = engine.processOrder(buy);

    check(
        sellResult.status == OrderStatus::ACCEPTED &&
        buyResult.status == OrderStatus::ACCEPTED &&
        engine.trades().size() == 1 &&
        engine.trades()[0].price == maxPrice &&
        engine.trades()[0].quantity == 5 &&
        book.isConsistent(),
        "Maximum representable price matches safely"
    );
}

    // TEST SUMMARY
    std::cout << "\n========== TEST SUMMARY ==========\n";
    std::cout << "Passed: " << passed << '\n';
    std::cout << "Failed: " << failed << '\n';

    return failed == 0 ? 0 : 1;
}