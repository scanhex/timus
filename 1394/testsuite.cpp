#include <bits/stdc++.h>

using namespace std;

struct TestCase {
  vector<int> ships;
  vector<int> rows;
};

static mt19937 rng(123456789);

static constexpr bool kAllowInvalid = false;
static constexpr int kEps = 1;

int rand_int(int lo, int hi) {
  return uniform_int_distribution<int>(lo, hi)(rng);
}

TestCase from_rows(const vector<vector<int>> &rows, bool shuffle_ships) {
  TestCase tc;
  for (const auto &row : rows) {
    int sum = 0;
    for (int v : row) {
      tc.ships.push_back(v);
      sum += v;
    }
    tc.rows.push_back(sum);
  }
  if (shuffle_ships) {
    shuffle(tc.ships.begin(), tc.ships.end(), rng);
  }
  return tc;
}

TestCase random_case(int n, int m, int min_len, int max_len, int min_row,
                     int max_row) {
  vector<int> sizes(m, min_row);
  int remaining = n - m * min_row;
  while (remaining > 0) {
    int idx = rand_int(0, m - 1);
    if (sizes[idx] < max_row) {
      sizes[idx]++;
      remaining--;
    }
  }
  vector<vector<int>> rows;
  rows.reserve(m);
  for (int i = 0; i < m; ++i) {
    vector<int> row;
    row.reserve(sizes[i]);
    for (int j = 0; j < sizes[i]; ++j) {
      row.push_back(rand_int(min_len, max_len));
    }
    rows.push_back(row);
  }
  return from_rows(rows, true);
}

TestCase equal_sum_case(int m, int row_size, int target, int min_len,
                        int max_len) {
  vector<vector<int>> rows;
  rows.reserve(m);
  for (int i = 0; i < m; ++i) {
    vector<int> row;
    for (;;) {
      row.clear();
      int sum = 0;
      for (int j = 0; j < row_size - 1; ++j) {
        int v = rand_int(min_len, max_len);
        row.push_back(v);
        sum += v;
      }
      int last = target - sum;
      if (last >= min_len && last <= max_len) {
        row.push_back(last);
        break;
      }
    }
    rows.push_back(row);
  }
  return from_rows(rows, true);
}

void maybe_add_eps(TestCase &tc) {
  if (!kAllowInvalid || tc.rows.empty()) {
    return;
  }
  int idx = rand_int(0, static_cast<int>(tc.rows.size()) - 1);
  tc.rows[idx] += kEps; // makes the instance unsatisfiable on purpose
}

void add_case(vector<TestCase> &cases, TestCase tc) {
  maybe_add_eps(tc);
  cases.push_back(std::move(tc));
}

int main() {
  vector<TestCase> cases;

  add_case(cases, TestCase{{1, 1}, {1, 1}});

  {
    TestCase tc;
    for (int i = 1; i <= 9; ++i) {
      tc.ships.push_back(i);
    }
    tc.rows = {9, 1, 8, 2, 7, 3, 6, 4, 5};
    shuffle(tc.ships.begin(), tc.ships.end(), rng);
    add_case(cases, std::move(tc));
  }

  {
    TestCase tc;
    tc.ships = {9, 8, 7, 6, 5, 4, 3, 2, 1, 1};
    tc.rows = {9, 8, 7, 6, 5, 4, 3, 2, 2};
    shuffle(tc.ships.begin(), tc.ships.end(), rng);
    add_case(cases, std::move(tc));
  }

  {
    TestCase tc;
    tc.ships.insert(tc.ships.end(), 50, 1);
    tc.ships.insert(tc.ships.end(), 49, 2);
    tc.rows = {74, 74};
    shuffle(tc.ships.begin(), tc.ships.end(), rng);
    add_case(cases, std::move(tc));
  }

  add_case(cases, equal_sum_case(9, 11, 55, 1, 9));

  {
    vector<int> ships;
    ships.reserve(99);
    for (int i = 1; i <= 99; ++i) {
      ships.push_back(i);
    }
    shuffle(ships.begin(), ships.end(), rng);
    vector<vector<int>> rows(9);
    for (int i = 0; i < 9; ++i) {
      for (int j = 0; j < 11; ++j) {
        rows[i].push_back(ships[i * 11 + j]);
      }
    }
    add_case(cases, from_rows(rows, true));
  }

  add_case(cases, random_case(60, 6, 1, 15, 8, 12));
  add_case(cases, random_case(20, 4, 70, 100, 5, 5));

  for (size_t i = 0; i < cases.size(); ++i) {
    const auto &tc = cases[i];
    cout << tc.ships.size() << " " << tc.rows.size() << "\n";
    for (int v : tc.ships) {
      cout << v << "\n";
    }
    for (int r : tc.rows) {
      cout << r << "\n";
    }
    if (i + 1 < cases.size()) {
      cout << "\n";
    }
  }

  return 0;
}
