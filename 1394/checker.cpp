#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

static int fail(int case_idx, const std::string &msg) {
  std::cerr << "BAD: test " << case_idx << ": " << msg << "\n";
  std::cout << "BAD\n";
  return 1;
}

int main(int argc, char **argv) {
  if (argc < 3) {
    return fail(1, "usage: checker <input> <output>");
  }

  std::ifstream in(argv[1]);
  if (!in) {
    return fail(1, "cannot open input file");
  }
  std::ifstream out(argv[2]);
  if (!out) {
    return fail(1, "cannot open output file");
  }

  int case_idx = 0;
  while (true) {
    int n = 0;
    int m = 0;
    if (!(in >> n >> m)) {
      break;
    }
    case_idx++;
    if (n <= 0 || m <= 0) {
      return fail(case_idx, "invalid N or M in input");
    }

    std::vector<int> ships(n);
    for (int i = 0; i < n; ++i) {
      if (!(in >> ships[i])) {
        return fail(case_idx, "missing ship lengths in input");
      }
    }
    std::vector<int> row_lengths(m);
    for (int i = 0; i < m; ++i) {
      if (!(in >> row_lengths[i])) {
        return fail(case_idx, "missing row lengths in input");
      }
    }

    std::unordered_map<int, int> counts;
    counts.reserve(static_cast<size_t>(n) * 2);
    for (int v : ships) {
      counts[v]++;
    }

    int total_used = 0;
    for (int i = 0; i < m; ++i) {
      int k = 0;
      if (!(out >> k)) {
        std::ostringstream oss;
        oss << "missing ship count for row " << (i + 1);
        return fail(case_idx, oss.str());
      }
      if (k <= 0) {
        std::ostringstream oss;
        oss << "row " << (i + 1) << " has non-positive ship count";
        return fail(case_idx, oss.str());
      }
      long long sum = 0;
      for (int j = 0; j < k; ++j) {
        int v = 0;
        if (!(out >> v)) {
          std::ostringstream oss;
          oss << "missing ship length in row " << (i + 1);
          return fail(case_idx, oss.str());
        }
        sum += v;
        auto it = counts.find(v);
        if (it == counts.end() || it->second == 0) {
          std::ostringstream oss;
          oss << "ship length " << v << " not available";
          return fail(case_idx, oss.str());
        }
        it->second--;
        total_used++;
      }
      if (sum != row_lengths[i]) {
        std::ostringstream oss;
        oss << "row " << (i + 1) << " sum " << sum << " != " << row_lengths[i];
        return fail(case_idx, oss.str());
      }
    }

    if (total_used != n) {
      std::ostringstream oss;
      oss << "used " << total_used << " ships, expected " << n;
      return fail(case_idx, oss.str());
    }
    std::vector<std::pair<int, int>> unused;
    unused.reserve(counts.size());
    for (const auto &kv : counts) {
      if (kv.second > 0) {
        unused.push_back(kv);
      }
    }
    if (!unused.empty()) {
      std::ostringstream oss;
      oss << "unused ships:";
      for (const auto &kv : unused) {
        oss << " len=" << kv.first << " x" << kv.second;
      }
      return fail(case_idx, oss.str());
    }
  }

  if (case_idx == 0) {
    return fail(1, "input header missing");
  }

  int extra = 0;
  if (out >> extra) {
    return fail(case_idx, "extra output tokens");
  }

  std::cout << "OK\n";
  return 0;
}
