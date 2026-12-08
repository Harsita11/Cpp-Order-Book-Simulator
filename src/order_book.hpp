#pragma once

#include <cstdint>
#include <deque>
#include <map>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

enum class Side { Buy, Sell };

struct Order {
    std::uint64_t id;
    Side side;
    std::int64_t price_ticks;
    std::uint64_t quantity;
};

struct Trade {
    std::uint64_t maker_order_id;
    std::uint64_t taker_order_id;
    std::int64_t price_ticks;
    std::uint64_t quantity;
};

class OrderBook {
public:
    // Limit orders use price-time priority. Prices are integer ticks to avoid
    // floating-point comparison errors.
    std::vector<Trade> add_limit(Order order);
    std::vector<Trade> add_market(std::uint64_t id, Side side, std::uint64_t quantity);
    bool cancel(std::uint64_t order_id);
    std::optional<std::int64_t> best_bid() const;
    std::optional<std::int64_t> best_ask() const;
    std::uint64_t resting_quantity(Side side, std::int64_t price_ticks) const;

private:
    using Queue = std::deque<Order>;
    std::map<std::int64_t, Queue, std::greater<>> bids_;
    std::map<std::int64_t, Queue> asks_;
    std::unordered_map<std::uint64_t, Side> order_sides_;

    std::vector<Trade> match(Order& incoming);
    void rest(const Order& order);
};
