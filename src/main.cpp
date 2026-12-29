#include <iostream>
#include <cstdlib>
#include <ctime>
#include <vector>
#include "market.h"
#include "order.h"
#include "orderbook.h"
#include "matching-engine.h"
#include "simulator.h"
#include "exchange.h"
int main()
{
    srand(time(0));
    Market market;
    market.initialize();
    OrderBook book;
    MatchingEngine engine(book);
    Exchange exchange(engine);
    

    std::vector<std::string> tickers;

    for (int i=0; i<market.companycount; i++)
    {
        tickers.push_back(market.company[i].ticker);
    }

    Simulator simulator(tickers, 42);

    
    const int marketRounds = 10;
    const int ordersPerRound = 10;

    for(int i=1; i<=marketRounds; i++)
    {
        std::cout << "\n========== MARKET ROUND "
              << i << " ==========\n";
              for(int j=0; j<ordersPerRound; j++)
              {
                Order order = simulator.generateOrder();

                std::cout << "\nTicker: " << order.ticker
                  << " | Side: "
                  << (order.side == Orderside::BUY ? "BUY" : "SELL")
                  << " | Price: Rs."
                    << std::fixed << std::setprecision(2)
                    << static_cast<double>(order.price) / 100.0
                  << " | Quantity: " << order.quantity
                  << "\n";

                OrderResult result = exchange.submitOrder(order);


                if (result.status == OrderStatus::ACCEPTED)
                {
                    std::cout << "Order accepted! ID: "
                            << result.orderId << "\n";
                }
                else
                {
                    std::cout << "Order rejected!\n";
                }

                std::cout << "BUY ORDERS: "
                        << book.totalBidCount() << "\n";

                std::cout << "SELL ORDERS: "
                        << book.totalAskCount() << "\n";


              }
    }


    engine.showTradeHistory();

    


std::cout<<"\n";
    std::cout << "============================================\n";
    std::cout << "        SEE | STOCK EXCHANGE ENGINE         \n";
    std::cout << "============================================\n";

    std::cout << "\n";
    std::cout << "MARKET STATUS: OPEN\n";
    std::cout << "Cash: Rs. 15,000.00\n";

    std::cout << "\n";
    std::cout << "--------------- MARKET WATCH ---------------\n";
    std::cout << "Ticker    Price      Open       High       Low     Volume\n";
    std::cout << "----------------------------------------------------------\n";

    for (int i=0; i<market.companycount; i++)
    {
        std::cout << market.company[i].ticker << "      "
          << "Rs."<< market.company[i].price << "     "
          << "Rs." << market.company[i].open << "     "
          << "Rs." << market.company[i].high << "     "
          << "Rs." << market.company[i].low << "   "
          <<  market.company[i].volume << "\n";
    }

    std::cout << "\n";
    std::cout << "--------------- MENU -----------------------\n";
    std::cout << "[1] Buy\n";
    std::cout << "[2] Sell\n";
    std::cout << "[3] Portfolio\n";
    std::cout << "[4] Market\n";
    std::cout << "[5] Exit\n";

    return 0;
}