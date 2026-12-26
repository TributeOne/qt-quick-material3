# SPDX-License-Identifier: BSD-3-Clause
# The springs of Material 3 Expressive (docs/decisions/0032): the singleton Springs with the
# value type springDescription, and for C++ code the framework's spring as a function of time
# (springsimulation.h). Not for apps: SpringController (springcontroller.h), a value that a
# spring moves to an end that may change on the way, on the clock of the motion object that
# owns it.
material3_add_part(
    SOURCES
        springsimulation.h springsimulation.cpp
        springs.h
        springcontroller.h springcontroller.cpp
    # the solutions of a spring round as the source's do (springsimulation.cpp)
    NO_FP_CONTRACT_SOURCES springsimulation.cpp
)
