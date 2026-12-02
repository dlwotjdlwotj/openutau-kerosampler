// Natural cubic spline standing in for the tk::spline library that OpenUtau's worldline
// effects include as "spline.h". Only what worldline uses is provided: build from strictly
// increasing knots, then evaluate. Second derivative 0 at both ends; outside the knots the
// spline continues as a straight line with the end slope.
#pragma once

#include <algorithm>
#include <cstddef>
#include <vector>

namespace tk {

class spline {
 public:
  spline(const std::vector<double>& x, const std::vector<double>& y) : x_(x), y_(y), m_(x.size(), 0.0) {
    const size_t n = x_.size();
    if (n < 3) return;  // two points: m = 0 gives the straight line through them
    // Tridiagonal system for the second derivatives m[1..n-2] (m[0] = m[n-1] = 0):
    // h[i-1] m[i-1] + 2 (h[i-1] + h[i]) m[i] + h[i] m[i+1] = 6 (d[i] - d[i-1]),
    // with h[i] = x[i+1] - x[i] and d[i] the slope of segment i. Solved by the Thomas algorithm.
    std::vector<double> diag(n, 0.0), rhs(n, 0.0);
    for (size_t i = 1; i + 1 < n; ++i) {
      double h0 = x_[i] - x_[i - 1], h1 = x_[i + 1] - x_[i];
      diag[i] = 2.0 * (h0 + h1);
      rhs[i] = 6.0 * ((y_[i + 1] - y_[i]) / h1 - (y_[i] - y_[i - 1]) / h0);
    }
    for (size_t i = 2; i + 1 < n; ++i) {
      double w = (x_[i] - x_[i - 1]) / diag[i - 1];
      diag[i] -= w * (x_[i] - x_[i - 1]);
      rhs[i] -= w * rhs[i - 1];
    }
    for (size_t i = n - 2; i >= 1; --i) {
      m_[i] = (rhs[i] - (x_[i + 1] - x_[i]) * m_[i + 1]) / diag[i];
    }
  }

  double operator()(double t) const {
    const size_t n = x_.size();
    if (n == 0) return 0.0;
    if (n == 1) return y_[0];
    if (t <= x_[0]) return y_[0] + Slope(0, true) * (t - x_[0]);
    if (t >= x_[n - 1]) return y_[n - 1] + Slope(n - 2, false) * (t - x_[n - 1]);
    size_t i = std::upper_bound(x_.begin(), x_.end(), t) - x_.begin() - 1;
    double h = x_[i + 1] - x_[i], a = (x_[i + 1] - t) / h, b = (t - x_[i]) / h;
    return a * y_[i] + b * y_[i + 1] + ((a * a * a - a) * m_[i] + (b * b * b - b) * m_[i + 1]) * h * h / 6.0;
  }

 private:
  // First derivative of segment i at its left (start) or right end.
  double Slope(size_t i, bool start) const {
    double h = x_[i + 1] - x_[i], d = (y_[i + 1] - y_[i]) / h;
    return start ? d - h * (2.0 * m_[i] + m_[i + 1]) / 6.0 : d + h * (m_[i] + 2.0 * m_[i + 1]) / 6.0;
  }

  std::vector<double> x_, y_, m_;
};

}  // namespace tk
