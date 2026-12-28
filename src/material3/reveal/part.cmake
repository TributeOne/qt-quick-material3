# SPDX-License-Identifier: BSD-3-Clause
# What brings the line that is edited into view, also above the on-screen keyboard:
# CaretReveal follows one text input, Reveal is the arithmetic. FlickableScroll is their
# inside, and that of the part tabs: one Flickable that is scrolled in a given time.
# hiddenfocus_p.h takes the focus from what has been scrolled out of sight.
material3_add_part(
    SOURCES reveal.h reveal.cpp caretreveal.h caretreveal.cpp
        flickablescroll_p.h flickablescroll.cpp hiddenfocus_p.h
)
