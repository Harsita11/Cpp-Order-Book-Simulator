#include "order_book.hpp"

#include <cassert>
#include <iostream>

int main() {
    OrderBook book;
    book.add_limit(Order{1, Side::Sell, 101, 5});
    book.add_limit(Order{2, Side::Sell, 101, 3});
    book.add_limit(Order{3, Side::Sell, 102, 4});

    auto trades = book.add_limit(Order{4, Side::Buy, 101, 6});
    assert(trades.size() == 2);
    assert(trades[0].maker_order_id == 1); // FIFO at the same price
    assert(trades[0].quantity == 5);
    assert(trades[1].maker_order_id == 2);
    assert(trades[1].quantity == 1);
    assert(book.resting_quantity(Side::Sell, 101) == 2);

    auto market_trades = book.add_market(5, Side::Buy, 5);
    assert(market_trades.size() == 2); // 2 @ 101, then 3 @ 102
    assert(market_trades[0].price_ticks == 101);
    assert(market_trades[1].price_ticks == 102);
    assert(book.resting_quantity(Side::Sell, 102) == 1);

    book.add_limit(Order{6, Side::Buy, 99, 10});
    assert(book.best_bid().value() == 99);
    assert(book.cancel(6));
    assert(!book.cancel(6));
    std::cout << "OrderBook tests passed\\n";
}
