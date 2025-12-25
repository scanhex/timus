#include <bits/stdc++.h>
using namespace std;

static mt19937 rng(123456789);
static int rnd(int l, int r) {
  return uniform_int_distribution<int>(l, r)(rng);
}

struct TestCase {
  vector<int> ships;
  vector<int> rows;
};

static void add_test(vector<TestCase> &tests, vector<int> ships,
                     vector<int> rows) {
  tests.push_back({std::move(ships), std::move(rows)});
}

static vector<int> split_sizes(int N, int M) {
  vector<int> sz(M, 1);
  int rem = N - M;
  for (int i = 0; i < M; i++) {
    if (i == M - 1) {
      sz[i] += rem;
      break;
    }
    int mx = rem - (M - i - 1);
    int add = (mx > 0 ? rnd(0, mx) : 0);
    sz[i] += add;
    rem -= add;
  }
  return sz;
}

static vector<int> sums_from(const vector<int> &ships, const vector<int> &sz) {
  vector<int> sums;
  sums.reserve(sz.size());
  int idx = 0;
  for (int s : sz) {
    int sum = 0;
    for (int k = 0; k < s; k++)
      sum += ships[idx++];
    sums.push_back(sum);
  }
  return sums;
}

static vector<int> reorder_ambiguous_first(vector<int> sums) {
  double avg = 0;
  for (int x : sums)
    avg += x;
  avg /= max(1, (int)sums.size());
  vector<int> id(sums.size());
  iota(id.begin(), id.end(), 0);
  stable_sort(id.begin(), id.end(), [&](int a, int b) {
    double da = fabs(sums[a] - avg), db = fabs(sums[b] - avg);
    if (da != db)
      return da < db;
    return sums[a] > sums[b];
  });
  vector<int> out;
  out.reserve(sums.size());
  for (int i : id)
    out.push_back(sums[i]);
  return out;
}

static vector<int> gen_profile(int N, int prof) {
  vector<int> a;
  a.reserve(N);
  for (int i = 0; i < N; i++) {
    int p = rnd(0, 999), x;
    if (prof == 0) {
      if (p < 650)
        x = rnd(1, 12);
      else if (p < 900)
        x = rnd(13, 25);
      else
        x = rnd(70, 100);
    } else if (prof == 1) {
      if (p < 550)
        x = 2 * rnd(1, 10);
      else if (p < 850)
        x = rnd(25, 65);
      else
        x = rnd(75, 100);
    } else if (prof == 2) {
      if (p < 200)
        x = rnd(1, 6);
      else if (p < 900)
        x = rnd(30, 70);
      else
        x = rnd(80, 100);
    } else {
      if (p < 150)
        x = rnd(1, 10);
      else
        x = rnd(80, 100);
    }
    a.push_back(x);
  }
  return a;
}

static void add_random_max(vector<TestCase> &tests, int N, int M, int prof) {
  auto ships = gen_profile(N, prof);
  shuffle(ships.begin(), ships.end(), rng);
  auto sz = split_sizes(N, M);
  auto rows = sums_from(ships, sz);
  rows = reorder_ambiguous_first(rows);
  shuffle(ships.begin(), ships.end(), rng);
  add_test(tests, std::move(ships), std::move(rows));
}

static void add_greedy_fail_small(vector<TestCase> &tests) {
  vector<int> ships = {100, 50, 50, 49, 49, 48, 48, 2, 2, 2,
                       97,  4,  4,  4,  3,  3,  3,  1, 1, 1};
  vector<int> rows = {100, 101, 120, 200};
  shuffle(ships.begin(), ships.end(), rng);
  add_test(tests, std::move(ships), std::move(rows));
}

static void add_parity_constrained(vector<TestCase> &tests) {
  const int N = 99, M = 9;
  vector<int> odds = {99, 97, 95, 93, 91, 89, 87, 85, 83};
  vector<int> evens;
  evens.reserve(N - M);
  evens.insert(evens.end(), 25, 2);
  evens.insert(evens.end(), 20, 4);
  evens.insert(evens.end(), 25, 100);
  evens.insert(evens.end(), (N - M) - (25 + 20 + 25), 98);
  shuffle(evens.begin(), evens.end(), rng);

  vector<int> rows;
  rows.reserve(M);
  auto sz = split_sizes((int)evens.size(), M);
  int idx = 0;
  for (int i = 0; i < M; i++) {
    int sum = odds[i];
    for (int k = 0; k < sz[i]; k++)
      sum += evens[idx++];
    rows.push_back(sum);
  }
  rows = reorder_ambiguous_first(rows);

  vector<int> ships = odds;
  ships.insert(ships.end(), evens.begin(), evens.end());
  shuffle(ships.begin(), ships.end(), rng);
  add_test(tests, std::move(ships), std::move(rows));
}

static void add_mod3_unique100(vector<TestCase> &tests) {
  const int N = 99, M = 9;
  vector<int> ships;
  ships.reserve(N);
  ships.push_back(100);
  ships.insert(ships.end(), 40, 3);
  ships.insert(ships.end(), 25, 6);
  ships.insert(ships.end(), 15, 9);
  ships.insert(ships.end(), 9, 99);
  ships.insert(ships.end(), 9, 96);
  shuffle(ships.begin(), ships.end(), rng);

  vector<int> mult3;
  for (int x : ships)
    if (x != 100)
      mult3.push_back(x);
  shuffle(mult3.begin(), mult3.end(), rng);

  vector<int> rows;
  rows.reserve(M);
  auto sz = split_sizes((int)mult3.size(), M - 1);
  int idx = 0;
  for (int i = 0; i < M - 1; i++) {
    int sum = 0;
    for (int k = 0; k < sz[i]; k++)
      sum += mult3[idx++];
    rows.push_back(sum);
  }
  rows = reorder_ambiguous_first(rows);
  rows.push_back(100);
  add_test(tests, std::move(ships), std::move(rows));
}

static void add_gap_breaker_many_ships(vector<TestCase> &tests) {
  const int N = 99, M = 9;
  vector<int> ships;
  ships.reserve(N);
  ships.insert(ships.end(), 55, 1);
  ships.insert(ships.end(), 22, 2);
  ships.insert(ships.end(), 22, 3);
  shuffle(ships.begin(), ships.end(), rng);
  vector<int> sz(M, 11);
  auto rows = sums_from(ships, sz);
  sort(rows.begin(), rows.end());
  add_test(tests, std::move(ships), std::move(rows));
}

static void add_equal_rows_symmetric(vector<TestCase> &tests) {
  vector<int> base = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
  vector<int> ships;
  ships.reserve(99);
  for (int i = 0; i < 9; i++)
    ships.insert(ships.end(), base.begin(), base.end());
  vector<int> rows(9, 66);
  shuffle(ships.begin(), ships.end(), rng);
  add_test(tests, std::move(ships), std::move(rows));
}

static void add_extreme_M2(vector<TestCase> &tests) {
  const int N = 99;
  auto ships = gen_profile(N, 2);
  shuffle(ships.begin(), ships.end(), rng);
  auto rows = sums_from(ships, vector<int>{1, N - 1});
  if (rows[0] < rows[1])
    swap(rows[0], rows[1]);
  shuffle(ships.begin(), ships.end(), rng);
  add_test(tests, std::move(ships), std::move(rows));
}

static void add_gradual_randoms(vector<TestCase> &tests) {
  const vector<pair<int, int>> ladder = {{12, 2}, {18, 3}, {24, 4}, {30, 5},
                                         {40, 6}, {55, 7}, {72, 8}, {99, 9}};
  for (size_t i = 0; i < ladder.size(); i++) {
    add_random_max(tests, ladder[i].first, ladder[i].second, (int)(i % 4));
  }
}

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);

  vector<TestCase> tests;

  add_greedy_fail_small(tests);
  add_parity_constrained(tests);
  add_mod3_unique100(tests);
  add_gap_breaker_many_ships(tests);
  add_equal_rows_symmetric(tests);
  add_extreme_M2(tests);

  add_gradual_randoms(tests);

  for (int i = 0; i < 5; i++)
    add_random_max(tests, 99, 9, 0);
  for (int i = 0; i < 5; i++)
    add_random_max(tests, 99, 9, 1);
  for (int i = 0; i < 4; i++)
    add_random_max(tests, 99, 9, 2);
  for (int i = 0; i < 3; i++)
    add_random_max(tests, 99, 9, 3);

  for (int i = 0; i < 4; i++)
    add_random_max(tests, 99, rnd(2, 8), rnd(0, 3));

  stable_sort(tests.begin(), tests.end(),
              [](const TestCase &a, const TestCase &b) {
                if (a.rows.size() != b.rows.size())
                  return a.rows.size() < b.rows.size();
                return a.ships.size() < b.ships.size();
              });

  for (size_t i = 0; i < tests.size(); i++) {
    const auto &t = tests[i];
    cout << t.ships.size() << " " << t.rows.size() << "\n";
    for (int x : t.ships)
      cout << x << "\n";
    for (int x : t.rows)
      cout << x << "\n";
    if (i + 1 < tests.size())
      cout << "\n";
  }
  return 0;
}
