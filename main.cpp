#include <algorithm>
#include <cctype>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <limits>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>
using namespace std;

struct Point {
  string name;
  double lat, lon;
};
double km(const Point &a, const Point &b) {
  const double rad = acos(-1.0) / 180.0;
  double x = sin((a.lat - b.lat) * rad / 2), y = sin((a.lon - b.lon) * rad / 2);
  return 12742.0 *
         asin(sqrt(clamp(x * x + cos(a.lat * rad) * cos(b.lat * rad) * y * y,
                         0.0, 1.0)));
}

int main() try {
  vector<Point> p;
  set<string> names;
  Point v;
  while (cin >> v.name) {
    if (!(cin >> v.lat >> v.lon) || !isfinite(v.lat) || !isfinite(v.lon) ||
        abs(v.lat) > 90 || abs(v.lon) > 180 || !names.insert(v.name).second ||
        p.size() >= 17 ||
        !all_of(v.name.begin(), v.name.end(), [](unsigned char c) {
          return isalnum(c) || c == '-' || c == '_';
        }))
      throw runtime_error("Expected unique label latitude longitude, up to 16 "
                          "stops plus depot");
    p.push_back(v);
  }
  if (p.size() < 2)
    throw runtime_error("Need a depot and at least one destination");
  const int n = int(p.size()) - 1, all = (1 << n) - 1;
  vector<vector<double>> d(n + 1, vector<double>(n + 1));
  for (int i = 0; i <= n; ++i)
    for (int j = 0; j <= n; ++j)
      d[i][j] = km(p[i], p[j]);
  double input = d[n][0];
  for (int i = 1; i <= n; ++i)
    input += d[i - 1][i];
  // dp[mask,last] holds the least cost from depot to last visiting exactly
  // mask.
  const double inf = numeric_limits<double>::infinity();
  vector<double> dp((all + 1) * n, inf);
  vector<int> prev(dp.size(), -1);
  for (int j = 0; j < n; ++j)
    dp[(1 << j) * n + j] = d[0][j + 1];
  for (int mask = 1; mask <= all; ++mask)
    for (int j = 0; j < n; ++j) {
      if (!(mask & (1 << j)))
        continue;
      for (int k = 0; k < n; ++k) {
        if (mask & (1 << k))
          continue;
        const int pos = (mask | (1 << k)) * n + k;
        double proposal = dp[mask * n + j] + d[j + 1][k + 1];
        if (proposal < dp[pos]) {
          dp[pos] = proposal;
          prev[pos] = j;
        }
      }
    }
  int last = -1;
  double cost = inf;
  for (int j = 0; j < n; ++j) {
    double total = dp[all * n + j] + d[j + 1][0];
    if (total < cost) {
      cost = total;
      last = j;
    }
  }
  vector<int> path{0};
  for (int mask = all; mask;) {
    path.push_back(last + 1);
    int parent = prev[mask * n + last];
    mask ^= 1 << last;
    last = parent;
  }
  path.push_back(0);
  reverse(path.begin(), path.end());
  cout << fixed << setprecision(6)
       << "{\"type\":\"Feature\",\"properties\":{\"original_km\":" << input
       << ",\"route_km\":" << cost << ",\"order\":[";
  for (size_t i = 0; i < path.size(); ++i)
    cout << (i ? "," : "") << '"' << p[path[i]].name << '"';
  cout << "]},\"geometry\":{\"type\":\"LineString\",\"coordinates\":[";
  for (size_t i = 0; i < path.size(); ++i) {
    const auto &s = p[path[i]];
    cout << (i ? "," : "") << "[" << s.lon << "," << s.lat << "]";
  }
  cout << "]}}\n";
  return !cout;
} catch (const exception &e) {
  cerr << e.what() << '\n';
  return 1;
}
