#include<cstddef>
#include<unordered_map>
#include<forward_list>
#include<stdexcept>
#include<utility>
#include<optional>
#include<iostream>

template<typename K, typename V>
class lru_cache {
private:
    using value_t = std::pair<K,V>;
    using node_t = std::optional<value_t>;

    using list_t = std::forward_list<node_t>;
    using iterator_t = list_t::iterator;

    using map_t = std::unordered_map<K, iterator_t>;

    using optional_value_t = std::optional<V>;

    list_t _list{};
    map_t _map{};
    const size_t _cap{0};
    size_t _size{0};

    V _get(K key, optional_value_t value = std::nullopt) {
        // get prev_it for key
        // insert after head
        // insert new node
        // update key pointing to head
        // update key point to new node
        // delete it
        // update key pointing to it
        // edge cases: size=1,2, it at the end, one past end
        auto map_it = _map.find(key);
        if (map_it == _map.end()) throw;

        const auto prev_it = map_it->second;
        // std::cerr<<"++++ old : prev_it=" << std::to_address(prev_it) << "\n";
        auto it = prev_it; ++it;
        // ! if *it throws no point catching it
        auto node = std::move_if_noexcept(*it); // ! move or copy but ensure node is owning
        if (value) node->second = value.value();
        const auto retval = node->second;

        const auto& head = _list.begin();
        // std::cerr << "> inserting";
        auto new_node_it = _insert_after(head, node);
        // std::cerr << " at " << std::to_address(new_node_it) << "\n";
        
        // ! case of this node itself being old first node is handled by setting _map[key] at last
        auto old_first_node_it = new_node_it; ++old_first_node_it;
        if (old_first_node_it != _list.end()) {
            // std::cerr << "   > old first node at " << std::to_address(old_first_node_it) << "\n";
            auto old_first_key = old_first_node_it->value().first;
            _map[old_first_key] = new_node_it;
        }
        _map[key] = head;
        // debug();

        // ! handle case of next_it == _list.end()
        auto next_it = it; ++next_it;
        if (next_it != _list.end()) {
            // std::cerr << "   > next node at " << std::to_address(next_it) << "\n";
            auto next_key = next_it->value().first;
            _map[next_key] = prev_it;
        }

        _erase_after(prev_it);
        // std::cerr<<"----- magic: prev_it=" << std::to_address(prev_it) << "\n";
        // debug();

        return retval;
    }

    void _evict() {
        // remove tail element (assume not cached, do a full scan)
        auto prev = _list.begin();
        auto curr = prev; ++curr;
        if (curr == _list.end()) return;

        auto next = curr; ++next;
        while(next != _list.end()) {
            prev = curr;
            curr = next;
            ++next;       
        }
        const auto& ev_key = curr->value().first;
        _map.erase(ev_key);
        _erase_after(prev);
    }

    template<typename... Args>
    auto _insert_after(Args&&... args) {
        ++_size;
        try {
            return _list.insert_after(std::forward<Args>(args)...);
        } catch(...) {
            --_size;
            throw;
        }
    }

    template<typename... Args>
    auto _erase_after(Args&&... args) {
        --_size;
        try {
            _list.erase_after(std::forward<Args>(args)...);
            return;
        } catch(...) {
            ++_size;
            throw;
        }
    }

public:
    explicit lru_cache(int cap = 1) : _cap(cap == 0 ? 1 : cap), _size(0) {
        _map.reserve(cap);
        _list.push_front(std::nullopt);
    }

    bool has(K key) const noexcept { return (_map.find(key) != _map.end()); }

    void debug() const noexcept {
        for(auto kv : _map) {
            std::cerr << "key=" << kv.first << ",prev_it=" << std::to_address(kv.second) << "\n";
        }
        std::cerr << std::endl;
        auto curr = _list.begin(); curr++;
        std::cerr << "head ptr=" << std::to_address(_list.begin()) << "->\n";
        while(curr != _list.end()) {
            std::cerr << "key=" << curr->value().first << ",value=" << curr->value().second << ",ptr=" << std::to_address(curr) << "->\n";
            curr++;
        }
        std::cerr << std::endl;
    }

    size_t size() const noexcept { return _size; }

    V get(K key) {
        return _get(key, std::nullopt);
    }

    void put(K key, V value) {
        // if already in map, run _get
        // else check for eviction then push it to head
        auto map_it = _map.find(key);
        if (map_it != _map.end()) {
            _get(key, { value });
            return;
        }
        else {
            if (_size >= _cap) {
                _evict();
            }
            node_t node{ std::in_place, key, value };
            const auto& head = _list.begin();
            auto new_node_it = _insert_after(head, node);

            auto old_first_node_it = new_node_it; ++old_first_node_it;
            if (old_first_node_it != _list.end()) {
                auto old_first_key = old_first_node_it->value().first;
                _map[old_first_key] = new_node_it;
            }
            _map[key] = head;
        }
    }
};