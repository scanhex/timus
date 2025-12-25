#include <algorithm>
#include <bitset>
#include <cassert>
#include <chrono>
#include <iostream>
#include <numeric>
#include <random>
#include <vector>

using namespace std;

using Clock = chrono::steady_clock;

const int MAXROW = 10001;
const int N = 100;

struct KnapPick {
  int sum = 0;
  bitset<N> ids;
};

uint32_t seed = 239;
uint32_t xrand() {
  seed ^= seed << 13;
  seed ^= seed >> 17;
  seed ^= seed << 5;
  return seed;
}

long long weight(int len, int type) {
  switch (type) {
  case 0:
    return xrand() % len;
  case 1:
    return len + (xrand() % (len * len));
  case 2:
    return len * len + (xrand() % (len * len * len));
  case 3:
    return len * len * len + (xrand() % (len * len * len * len));
  case 4:
    return xrand() % int(sqrt(len));
  }
  assert(false);
}

KnapPick pick_knapsack(const vector<int> &ship_len, bitset<N> avail, int cap,
                       mt19937 &rng) {
  const long long NEG = -(1LL << 60);

  static long long dp[MAXROW];
  static bitset<N> used[MAXROW];

  fill(dp, dp + cap + 1, NEG);
  dp[0] = 0;
  used[0].reset();

  vector<int> ids;
  for (int i = 0; i < ship_len.size(); ++i) {
    if (avail.test(i))
      ids.push_back(i);
  }

  int wtype = xrand() % 5;

  for (int i = 0; i < (int)ids.size(); ++i) {
    int id = ids[i];
    int len = ship_len[id];
    if (len > cap)
      continue;
    long long w = weight(len, wtype);

    for (int l = cap - len; l >= 0; --l) {
      if (dp[l] == NEG)
        continue;
      int nl = l + len;
      long long cand = dp[l] + w;

      if (cand > dp[nl]) {
        dp[nl] = cand;
        used[nl] = used[l];
        used[nl].set(id);
      }
    }
  }

  int top = 0;
  while (xrand() % 4 == 0)
    ++top;
  int best = 0;
  for (int l = cap; l >= 0; --l) {
    if (dp[l] == NEG)
      continue;
    best = l;
    if (top-- == 0)
      break;
  }

  return {best, used[best]};
}

bool solve(const vector<int> &s, const vector<int> &r) {
  auto start = Clock::now();
  const int kTimeLimitMs = 10000;

  const int n = (int)s.size();
  const int m = (int)r.size();

  mt19937 rng((uint64_t)Clock::now().time_since_epoch().count());

  vector<int> base_rows(m);
  iota(base_rows.begin(), base_rows.end(), 0);

  vector<int> all_ship_ids(n);
  iota(all_ship_ids.begin(), all_ship_ids.end(), 0);

  auto elapsed_ms = [&]() -> long long {
    return chrono::duration_cast<chrono::milliseconds>(Clock::now() - start)
        .count();
  };

  while (elapsed_ms() < kTimeLimitMs) {
    vector<int> rows = base_rows;
    shuffle(rows.begin(), rows.end(), rng);

    vector<char> used(n, false);
    vector<bitset<N>> res(m);

    bitset<N> rem;
    for (int i = 0; i < n; ++i) {
      rem.set(i);
    }

    for (int rid : rows) {
      int cap = r[rid];
      auto pick = pick_knapsack(s, rem, cap, rng);

      res[rid] = pick.ids;

      rem &= ~pick.ids;
    }

    if (rem.none()) {
      for (int i = 0; i < m; ++i) {
        cout << res[i].count() << "\n";
        for (int j = 0; j < n; ++j) {
          if (res[i][j]) {
            cout << s[j] << ' ';
          }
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
  clock_t max_runtime = 0;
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
    max_runtime = max(max_runtime, clock() - start);
  }
#ifdef ONPC
  cerr << "Max runtime: " << max_runtime * 1000 / CLOCKS_PER_SEC << " ms\n";
#endif
}
