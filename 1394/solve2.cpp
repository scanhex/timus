#include <algorithm>
#include <bitset>
#include <cassert>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <random>
#include <vector>

using namespace std;

using Clock = chrono::steady_clock;
using TimePoint = chrono::time_point<Clock>;

const int MAXROW = 10001;
const int N = 100;
const int M_MAX = 10;

struct KnapPick {
  int sum = 0;
  bitset<N> ids;
};

struct RowState {
  vector<long long> weights; // weights for each ship in this row
  int row_length;            // original row length from input
  int row_index;             // original index in input
};

class AnnealingSolver {
private:
  vector<int> ship_len;
  vector<int> row_len;
  int n, m;
  mt19937 rng;

  vector<RowState> rows;
  vector<int> row_order;

  // Current state
  vector<bitset<N>> assignment;
  bitset<N> used;
  bitset<N> remaining;
  int total_unused_length;

  // Best state found
  vector<bitset<N>> best_assignment;
  int best_total_unused_length;

  // Timing
  TimePoint start_time;
  const long long TIME_LIMIT_MS = 1200;

  // Simulated annealing parameters
  double initial_temperature = 1000.0;
  double final_temperature = 1e-8;
  double cooling_rate = 0.9995;

public:
  AnnealingSolver(const vector<int> &s, const vector<int> &r)
      : ship_len(s), row_len(r), n(s.size()), m(r.size()) {
    rng.seed(chrono::steady_clock::now().time_since_epoch().count());
    start_time = Clock::now();

    // Initialize rows with random weights
    rows.resize(m);
    for (int i = 0; i < m; i++) {
      rows[i].weights.resize(n);
      rows[i].row_length = row_len[i];
      rows[i].row_index = i;

      // Initialize weights for each ship in this row
      for (int j = 0; j < n; j++) {
        rows[i].weights[j] = initialize_weight(ship_len[j]);
      }
    }

    // Initialize row order
    row_order.resize(m);
    iota(row_order.begin(), row_order.end(), 0);
    shuffle(row_order.begin(), row_order.end(), rng);

    assignment.resize(m);
    best_assignment.resize(m);
    best_total_unused_length = 1e9;
  }

private:
  long long initialize_weight(int len) {
    switch (rng() % 5) {
    case 0:
      return len + (rng() % (len * len));
    case 1:
      return len * len + (rng() % (len * len * len));
    case 2:
      return len * len * len + (rng() % (len * len * len * len));
    case 3:
      return rng() % int(sqrt(max(1, len)));
    case 4:
      return rng() % len;
    }
    return len;
  }

  long long get_weight(int ship_id, int row_idx) {
    return rows[row_idx].weights[ship_id];
  }

  KnapPick pick_knapsack(const bitset<N> &avail, int row_idx, int cap) {
    const long long NEG = -(1LL << 60);

    static long long dp[MAXROW];
    static bitset<N> used_dp[MAXROW];

    fill(dp, dp + cap + 1, NEG);
    dp[0] = 0;
    used_dp[0].reset();

    vector<int> ids;
    for (int i = 0; i < n; ++i) {
      if (avail.test(i))
        ids.push_back(i);
    }

    for (int i = 0; i < (int)ids.size(); ++i) {
      int id = ids[i];
      int len = ship_len[id];
      if (len > cap)
        continue;
      long long w = get_weight(id, row_idx);

      for (int l = cap - len; l >= 0; --l) {
        if (dp[l] == NEG)
          continue;
        int nl = l + len;
        long long cand = dp[l] + w;

        if (cand > dp[nl]) {
          dp[nl] = cand;
          used_dp[nl] = used_dp[l];
          used_dp[nl].set(id);
        }
      }
    }

    int best = 0;
    for (int l = 1; l <= cap; ++l) {
      if (dp[l] == NEG)
        continue;
      if (l > best || (l == best && dp[l] > dp[best]))
        best = l;
    }

    return {best, used_dp[best]};
  }

  int evaluate_state() {
    // Reset state
    for (int i = 0; i < m; i++) {
      assignment[i].reset();
    }
    used.reset();

    // Process rows in current order
    for (int i = 0; i < m; i++) {
      int row_idx = row_order[i];
      int cap = rows[row_idx].row_length;

      bitset<N> avail = remaining & ~used;
      auto pick = pick_knapsack(avail, row_idx, cap);

      assignment[row_idx] = pick.ids;
      used |= pick.ids;
    }

    // Calculate unused length
    total_unused_length = 0;
    for (int i = 0; i < n; i++) {
      if (!used.test(i)) {
        total_unused_length += ship_len[i];
      }
    }

    return total_unused_length;
  }

  void mutate_row_order() {
    int a = rng() % m;
    int b = rng() % m;
    swap(row_order[a], row_order[b]);
  }

  void mutate_weight() {
    int row_idx = rng() % m;
    int ship_idx = rng() % n;

    // Save old weight
    long long old_weight = rows[row_idx].weights[ship_idx];

    // Change to one of 5 preset values
    int len = ship_len[ship_idx];
    switch (rng() % 5) {
    case 0:
      rows[row_idx].weights[ship_idx] = len + (rng() % (len * len));
      break;
    case 1:
      rows[row_idx].weights[ship_idx] = len * len + (rng() % (len * len * len));
      break;
    case 2:
      rows[row_idx].weights[ship_idx] =
          len * len * len + (rng() % (len * len * len * len));
      break;
    case 3:
      rows[row_idx].weights[ship_idx] = rng() % int(sqrt(max(1, len)));
      break;
    case 4:
      rows[row_idx].weights[ship_idx] = rng() % len;
      break;
    }

    // For rollback if needed
    rows[row_idx].weights[ship_idx] = old_weight;
  }

  bool accept_worse_solution(double temperature, int delta) {
    if (delta <= 0)
      return true;
    double prob = exp(-delta / temperature);
    return uniform_real_distribution<double>(0, 1)(rng) < prob;
  }

  bool time_left() {
    auto elapsed =
        chrono::duration_cast<chrono::milliseconds>(Clock::now() - start_time)
            .count();
    return elapsed < TIME_LIMIT_MS;
  }

  void save_best_state() {
    if (total_unused_length < best_total_unused_length) {
      best_total_unused_length = total_unused_length;
      best_assignment = assignment;
    }
  }

  void restore_best_state() {
    total_unused_length = best_total_unused_length;
    assignment = best_assignment;
  }

public:
  bool solve() {
    // Initial remaining set
    remaining.set();
    for (int i = 0; i < n; i++) {
      remaining.set(i);
    }

    // Initial evaluation
    evaluate_state();
    save_best_state();

    double temperature = initial_temperature;

    int iteration = 0;
    int no_improvement = 0;
    const int MAX_NO_IMPROVEMENT = 1000;

    while (time_left() && temperature > final_temperature) {
      iteration++;

      if (best_total_unused_length == 0) {
        for (int i = 0; i < m; i++) {
          cout << best_assignment[i].count() << "\n";
          bool first = true;
          for (int j = 0; j < n; j++) {
            if (best_assignment[i][j]) {
              if (!first)
                cout << " ";
              cout << ship_len[j];
              first = false;
            }
          }
          cout << "\n";
        }
        return true;
      }

      // Save current state
      auto old_row_order = row_order;
      auto old_rows = rows;
      int old_score = total_unused_length;

      // Mutate
      if (rng() % 2 == 0) {
        mutate_row_order();
      } else {
        mutate_weight();
      }

      // Evaluate new state
      evaluate_state();

      // Accept or reject
      int delta = total_unused_length - old_score;
      if (!accept_worse_solution(temperature, delta)) {
        // Reject mutation
        row_order = old_row_order;
        rows = old_rows;
        total_unused_length = old_score;
      } else {
        // Accept mutation
        save_best_state();
        if (total_unused_length < old_score) {
          no_improvement = 0;
          if (total_unused_length == 0) {
            break;
          }
        } else {
          no_improvement++;
        }
      }

      // Cool down
      temperature *= cooling_rate;

      // Restart if stuck
      if (no_improvement > MAX_NO_IMPROVEMENT) {
        // Reset to best state
        restore_best_state();

        // Randomly perturb
        for (int i = 0; i < 10; i++) {
          if (rng() % 2 == 0) {
            mutate_row_order();
          } else {
            mutate_weight();
          }
        }
        evaluate_state();
        save_best_state();

        no_improvement = 0;
        temperature =
            initial_temperature *
            (0.5 + 0.5 * uniform_real_distribution<double>(0, 1)(rng));
      }
    }

    return false;
  }
};

bool solve(const vector<int> &s, const vector<int> &r) {
  AnnealingSolver solver(s, r);
  return solver.solve();
}

int main() {
  ios::sync_with_stdio(false);
  cin.tie(0);

  int n, m;
  while (cin >> n >> m) {
    vector<int> s(n);
    for (int i = 0; i < n; ++i) {
      cin >> s[i];
    }
    vector<int> r(m);
    for (int i = 0; i < m; ++i) {
      cin >> r[i];
    }

    auto start = clock();
    if (!solve(s, r)) {
      cerr << "Time limit exceeded. Test: \n";
      cerr << n << ' ' << m << '\n';
      for (auto &x : s)
        cerr << x << '\n';
      for (auto &x : r)
        cerr << x << '\n';
      cerr << "TLE :(" << endl;
      return 239;
    }
  }

  return 0;
}
