#include <algorithm>
#include <chrono>
#include <iostream>
#include <numeric>
#include <random>
#include <vector>

using namespace std;

struct Ship {
  int length;
  int id;
};

struct Row {
  int target_length;
  int original_index;
  vector<int> ships;
};

bool solve(vector<int> s_lengths, vector<int> r_lengths) {
  int n = s_lengths.size();
  int m = r_lengths.size();

  long long sum_s = accumulate(s_lengths.begin(), s_lengths.end(), 0LL);
  long long sum_r = accumulate(r_lengths.begin(), r_lengths.end(), 0LL);

  // If total lengths don't match, no solution is possible
  if (sum_s != sum_r)
    return false;

  auto start_time = chrono::steady_clock::now();
  mt19937 rng(1337);

  vector<Row> rows(m);
  for (int i = 0; i < m; ++i) {
    rows[i].target_length = r_lengths[i];
    rows[i].original_index = i;
  }

  while (true) {
    auto now = chrono::steady_clock::now();
    if (chrono::duration_cast<chrono::milliseconds>(now - start_time).count() >
        490) {
      break;
    }

    // Randomize row processing order
    vector<int> row_order(m);
    iota(row_order.begin(), row_order.end(), 0);
    shuffle(row_order.begin(), row_order.end(), rng);

    vector<Ship> available_ships;
    for (int i = 0; i < n; ++i) {
      available_ships.push_back({s_lengths[i], i});
    }

    vector<vector<int>> results(m);
    bool possible = true;

    for (int idx : row_order) {
      int target = rows[idx].target_length;

      // dp[v] stores the maximum weight (sum of squares) for sum v
      // parent_ship_idx[v] stores the index in 'available_ships' used to reach
      // sum v
      vector<long long> dp(target + 1, -1);
      vector<int> parent_ship_idx(target + 1, -1);
      dp[0] = 0;

      for (int i = 0; i < (int)available_ships.size(); ++i) {
        int len = available_ships[i].length;
        long long weight = len * len;
        for (int v = target; v >= len; --v) {
          long long new_weight = dp[v - len] + weight;
          if (new_weight > dp[v]) {
            dp[v] = new_weight;
            parent_ship_idx[v] = i;
          }
        }
      }

      int curr = target;
      while (dp[curr] == -1)
        --curr;
      vector<int> used_indices;
      while (curr > 0) {
        int ship_idx = parent_ship_idx[curr];
        results[idx].push_back(available_ships[ship_idx].length);
        used_indices.push_back(ship_idx);
        curr -= available_ships[ship_idx].length;
      }

      sort(used_indices.rbegin(), used_indices.rend());
      for (int s_idx : used_indices) {
        available_ships.erase(available_ships.begin() + s_idx);
      }
    }

    if (available_ships.empty()) {
      for (int i = 0; i < m; ++i) {
        cout << results[i].size() << "\n";
        for (int j = 0; j < (int)results[i].size(); ++j) {
          cout << results[i][j] << (j + 1 == (int)results[i].size() ? "" : " ");
        }
        cout << "\n";
      }
      return true;
    }
  }

  return false;
}

int main() {
  ios::sync_with_stdio(false);
  cin.tie(0);

  int n, m;
  while (cin >> n >> m) {
    vector<int> s(n);
    for (int i = 0; i < n; ++i)
      cin >> s[i];
    vector<int> r(m);
    for (int i = 0; i < m; ++i)
      cin >> r[i];

    if (!solve(s, r)) {
      cout << "Time limit exceeded. Test: \n";
      cout << n << ' ' << m << '\n';
      for (auto &x : s)
        cout << x << '\n';
      for (auto &x : r)
        cout << x << '\n';
      return 239;
    }
  }
  return 0;
}
