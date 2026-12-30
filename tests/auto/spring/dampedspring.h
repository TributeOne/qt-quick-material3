// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include <cmath>
#include <utility>

// A spring at a time, in seconds, on its way from one place to another with a velocity: the
// solution of the damped oscillator, by the stiffness and the damping ratio that Compose
// names (at most 1). Written for the tests, so that the style's own springs are not compared
// with themselves.
struct Spring
{
    double stiffness;
    double ratio;

    // The place and the velocity
    std::pair<double, double> at(double seconds, double from, double to,
                                 double velocity = 0.0) const
    {
        const double w = std::sqrt(stiffness);
        const double x = from - to;
        if (ratio == 1.0) {
            const double c = velocity + w * x;
            const double e = std::exp(-w * seconds);
            return { to + (x + c * seconds) * e, (c - w * (x + c * seconds)) * e };
        }
        const double d = w * std::sqrt(1.0 - ratio * ratio);
        const double a = ratio * w;
        const double c = (velocity + a * x) / d;
        const double e = std::exp(-a * seconds);
        const double place = x * std::cos(d * seconds) + c * std::sin(d * seconds);
        const double turn = -x * d * std::sin(d * seconds) + c * d * std::cos(d * seconds);
        return { to + place * e, (turn - a * place) * e };
    }
};
