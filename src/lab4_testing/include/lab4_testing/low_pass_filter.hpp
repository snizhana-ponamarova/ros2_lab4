#pragma once
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#include <vector>

class LowPassFilter {
public:
    explicit LowPassFilter(double alpha = 0.5) : alpha_(alpha) {
        if (!std::isfinite(alpha) || alpha <= 0.0 || alpha > 1.0) {
            throw std::invalid_argument("Invalid alpha");
        }
    }

    std::vector<double> apply(const std::vector<double>& input) const {
        // Критичні помилки перевіряються навіть у Release-збірці.
        if (input.empty()) {
            std::fputs("Empty input array\n", stderr);
            std::abort();
        }
        for (double value : input) {
            if (!std::isfinite(value)) {
                std::fputs("Non-finite input value\n", stderr);
                std::abort();
            }
        }
        std::vector<double> result;
        result.reserve(input.size());
        result.push_back(input.front());
        // Експоненційне згладжування: y[n] = a*x[n] + (1-a)*y[n-1].
        for (std::size_t i = 1; i < input.size(); ++i) {
            result.push_back(alpha_ * input[i] + (1.0 - alpha_) * result.back());
        }
        return result;
    }
private:
    double alpha_;
};
