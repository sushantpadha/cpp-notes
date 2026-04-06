#include <algorithm>
#include<bits/stdc++.h>
#include <cstdlib>
using namespace std;

template <typename T>
struct Event {
    T id; T start; T end; T price;
};

template <typename T>
struct SortComp {
    bool operator()(const Event<T>& a, const Event<T>& b) const {
      if (a.start == b.start) return a.end > b.end;
      return a.start < b.start;
    }
};

template <typename T>
struct LBSort {
    bool operator()(const T& b, const Event<T>& a) const {
        return a.start < b;
    }
};

template <typename T>
pair<T, vector<T>> solve(vector<Event<T>>& events) {
  sort(events.begin(), events.end(), SortComp<T>());
  // sorted by L,-R
  int n = static_cast<int>(events.size());
  vector<T> dp(n+1, 0);

  T total = 0;
  vector<T> chosen(n, -1);

  for(int i = n-1; i >=0; --i) {
    auto it = upper_bound(events.begin() + i, events.end(), events[i].end, LBSort<T>());
    T prev = 0; int j = i;
    if (it != events.end()) {
      j = distance(events.begin(), it);
      prev = dp[j];
    }
    if (prev + events[i].price > dp[i+1]) {
      dp[i] = prev + events[i].price;
      chosen[i] = i;
    } else {
      dp[i] = dp[i+1];
      chosen[i] = chosen[i+1];
    }
  }

  return {total = dp[0], chosen};
}

int main() {
    // Format: {id, start, end, price}
    vector<Event<int>> events = {
        {1, 1, 2, 50},
        {2, 3, 5, 20},
        {3, 6, 19, 100},
        {4, 2, 100, 200}
    };

    auto [maxProfit, lst] = solve(events);
    cout << "Maximum Profit: " << maxProfit << endl;
    for(int i = 0; i < (int)lst.size(); ) {
      if (lst[i] == i) { cout << i << " "; i++; }
      else { i = lst[i]; }
    }
    cout << "\n";

    // Additional Test Case: Overlapping high value vs non-overlapping low values
    vector<Event<int>> events2 = {
        {1, 1, 5, 20},
        {2, 6, 10, 20},
        {3, 1, 10, 50}
    };

    auto [maxProfit2, lst2] = solve(events2);
    cout << "Maximum Profit: " << maxProfit2 << endl;
    for(auto x : lst2) cout << x << " ";
    cout << "\n";

    return 0;
}