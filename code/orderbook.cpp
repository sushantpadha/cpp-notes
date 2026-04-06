#include <bits/stdc++.h>
using namespace std;

using Price64  = int64_t;
using Quantity = uint32_t;
using OrderId  = uint64_t;

enum class Side : uint8_t { Buy, Sell };

struct Order {
    OrderId  id;
    Side     side;
    Price64  price;
    Quantity qty;
};

// PriceLevel: all orders resting at one price, FIFO ordered.
struct PriceLevel {
    std::list<Order> orders;   // std::list: O(1) erase-by-iterator
    Quantity         total_qty = 0;
};

class OrderBook {
public:
    // std::greater<> → highest price at begin() → best bid first
    std::map<Price64, PriceLevel, std::greater<Price64>> bids_;

    // default std::less<> → lowest price at begin() → best ask first
    std::map<Price64, PriceLevel> asks_;

    // O(1) lookup by order id for cancel/modify
    struct Loc {
        Side                           side;
        Price64                        price;
        std::list<Order>::iterator   it;
    };
    std::unordered_map<OrderId, Loc> order_map_;
    
    void add(Order o) {
        if (o.side == Side::Buy) {
            auto it = bids_[o.price].orders.insert(bids_[o.price].orders.end(), o);
            bids_[o.price].total_qty += o.qty;
            order_map_[o.id] = {Side::Buy, o.price, it};
        } else {
            auto it = asks_[o.price].orders.insert(asks_[o.price].orders.end(), o);
            asks_[o.price].total_qty += o.qty;
            order_map_[o.id] = {Side::Sell, o.price, it};
        }
    }

    optional<Price64> best_bid() const {
        if (bids_.empty()) return nullopt;
        return bids_.begin()->first;
    }

    void modify_order(Order o, Quantity new_qty) {
        auto map_it = order_map_.find(o.id);
        if (map_it == order_map_.end()) return;

        auto& [side, price, it] = map_it->second;

        if (side == Side::Buy) {
            Quantity delta = (new_qty - o.qty);
            bids_[price].total_qty += delta;
            it->qty = new_qty;
            if (delta > 0) {
                
            }
        }
    }
};
