#include "order_book.hpp"

#include <algorithm>
#include <stdexcept>

std::vector<Trade> OrderBook::add_limit(Order order) {
    if (order.quantity == 0 || order.price_ticks <= 0) {
        throw std::invalid_argument("limit order requires positive price and quantity");
    }
    if (order_sides_.count(order.id)) {
        throw std::invalid_argument("duplicate live order id");
    }
    auto trades = match(order);
    if (order.quantity > 0) rest(order);
    return trades;
}

std::vector<Trade> OrderBook::add_market(std::uint64_t id, Side side, std::uint64_t quantity) {
    if (quantity == 0) throw std::invalid_argument("market order quantity must be positive");
    if (order_sides_.count(id)) throw std::invalid_argument("duplicate live order id");
    Order order{id, side, side == Side::Buy ? INT64_MAX : 0, quantity};
    return match(order); // Any unfilled market quantity is cancelled, never rested.
}

std::vector<Trade> OrderBook::match(Order& incoming) {
    std::vector<Trade> trades;
    auto match_against = [&](auto& opposite) {
        while (incoming.quantity > 0 && !opposite.empty()) {
            auto level = opposite.begin();
            const bool crosses = incoming.side == Side::Buy
                ? incoming.price_ticks >= level->first
                : incoming.price_ticks <= level->first;
            if (!crosses) break;

            auto& queue = level->second;
            Order& resting = queue.front();
            const auto executed = std::min(incoming.quantity, resting.quantity);
            trades.push_back(Trade{resting.id, incoming.id, resting.price_ticks, executed});
            incoming.quantity -= executed;
            resting.quantity -= executed;
            if (resting.quantity == 0) {
                order_sides_.erase(resting.id);
                queue.pop_front();
            }
            if (queue.empty()) opposite.erase(level);
        }
    };
    if (incoming.side == Side::Buy) match_against(asks_);
    else match_against(bids_);
    return trades;
}

void OrderBook::rest(const Order& order) {
    if (order.side == Side::Buy) bids_[order.price_ticks].push_back(order);
    else asks_[order.price_ticks].push_back(order);
    order_sides_[order.id] = order.side;
}

bool OrderBook::cancel(std::uint64_t order_id) {
    auto side_it = order_sides_.find(order_id);
    if (side_it == order_sides_.end()) return false;
    auto remove_from = [&](auto& book) {
        for (auto level = book.begin(); level != book.end(); ++level) {
            auto& queue = level->second;
            auto it = std::find_if(queue.begin(), queue.end(), [order_id](const Order& o) {
                return o.id == order_id;
            });
            if (it != queue.end()) {
                queue.erase(it);
                if (queue.empty()) book.erase(level);
                return true;
            }
        }
        return false;
    };
    const bool removed = side_it->second == Side::Buy ? remove_from(bids_) : remove_from(asks_);
    if (removed) order_sides_.erase(side_it);
    return removed;
}

std::optional<std::int64_t> OrderBook::best_bid() const {
    if (bids_.empty()) return std::nullopt;
    return bids_.begin()->first;
}

std::optional<std::int64_t> OrderBook::best_ask() const {
    if (asks_.empty()) return std::nullopt;
    return asks_.begin()->first;
}

std::uint64_t OrderBook::resting_quantity(Side side, std::int64_t price_ticks) const {
    auto sum_at_price = [price_ticks](const auto& book) {
        auto it = book.find(price_ticks);
        if (it == book.end()) return std::uint64_t{0};
        std::uint64_t total = 0;
        for (const auto& order : it->second) total += order.quantity;
        return total;
    };
    return side == Side::Buy ? sum_at_price(bids_) : sum_at_price(asks_);
}
