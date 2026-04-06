#include<bits/stdc++.h>
using namespace std;

template <typename T>
struct Job {
    T arrival;
    T duration;
    T remaining;
    T id;

    Job(T a, T b, T c) : arrival(a), duration(b), remaining(b), id(c) {}
};

template <typename T>
struct ArrivalComp {
    bool operator()(const Job<T>& a, const Job<T>& b) const {
        return a.arrival < b.arrival;
    }
};

template <typename T>
struct RemainingSort {
    bool operator()(const Job<T>& a, const Job<T>& b) const {
        if (a.remaining == b.remaining) return a.arrival > b.arrival;
        return a.remaining > b.remaining;
    }
};

template <typename T>
vector<pair<T, T>> schedule_preemptive(vector<Job<T>>& jobs) {
    sort(jobs.begin(), jobs.end(), ArrivalComp<T>());

    priority_queue<Job<T>, vector<Job<T>>, RemainingSort<T>> pq;

    int i = 0;
    int n = static_cast<int>(jobs.size());

    vector<pair<T, T>> order;

    T time = 0;
    int completed = 0;

    while(completed < n)
    {
      while (i < n && jobs[i].arrival <= time) {
        jobs[i].remaining = jobs[i].duration;
        pq.push(jobs[i]);
        i++;
      }

      if (pq.empty()) {
        time = jobs[i].arrival; continue;
      }

      auto picked = pq.top(); pq.pop();

      T nextEventTime = (i < n) ? jobs[i].arrival : numeric_limits<T>::max();
      T timeToRun = min(picked.remaining, nextEventTime - time);

      if (!order.empty() && order.back().first == picked.id) {
        order.back().second += timeToRun;
      } else {
        order.emplace_back(picked.id, timeToRun);
      }

      picked.remaining -= timeToRun;
      if (picked.remaining == 0) {
        completed++;
      } else {
        pq.push(move(picked));
      }
      time += timeToRun;
    }

    cout << "Ended at " << time << "\n";

    return order;
}

int main() {
    vector<Job<int>> jobs = {{1, 4, 1}, {3, 4, 2}, {0, 6, 3}};
    auto log = schedule_preemptive(jobs);
    
    cout << "Execution Segments (ID, Duration):\n";
    for (const auto& p : log)
        cout << "Job " << p.first << " for " << p.second << " units | ";
    cout << endl;

    return 0;
}