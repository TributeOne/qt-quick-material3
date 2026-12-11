# SPDX-License-Identifier: BSD-3-Clause
# The motion tokens: the singletons Durations and Easings, and the curve type Cubic that
# C++ code evaluates.
material3_add_part(
    SOURCES durations.h easings.h easings.cpp
)
