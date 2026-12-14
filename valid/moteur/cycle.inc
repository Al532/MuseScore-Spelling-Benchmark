/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2021 MuseScore Limited and others
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */
// Extracted for isolated cycle tests (score.cpp).
static bool isEnharmonicCycleSpelling(int tpc)
{
    return tpc >= Tpc::TPC_F_BB && tpc <= Tpc::TPC_B_SS
           && tpc != Tpc::TPC_F_BB && tpc != Tpc::TPC_C_BB && tpc != Tpc::TPC_E_SS && tpc != Tpc::TPC_B_SS;
}

static int nextSingleEnharmonic(int tpc, int origin)
{
    const bool downward = origin == Tpc::TPC_C_B || origin == Tpc::TPC_C
                          || origin == Tpc::TPC_F_B || origin == Tpc::TPC_F;
    const auto order = [origin, downward](int candidate) {
        const int distance = downward ? candidate - origin : origin - candidate;
        // Keep the original direction when two alternatives need equally many accidentals.
        return std::tuple { std::abs(int(tpc2alter(candidate))), distance < 0, distance };
    };

    int first = origin;
    while (first - TPC_DELTA_ENHARMONIC >= Tpc::TPC_F_BB) {
        first -= TPC_DELTA_ENHARMONIC;
    }
    if (first < Tpc::TPC_F_BB) {
        first += TPC_DELTA_ENHARMONIC;
    }

    int firstAlternative = Tpc::TPC_INVALID;
    int next = Tpc::TPC_INVALID;
    for (int candidate = first; candidate <= Tpc::TPC_B_SS; candidate += TPC_DELTA_ENHARMONIC) {
        if (candidate == origin || !isEnharmonicCycleSpelling(candidate)) {
            continue;
        }
        if (firstAlternative == Tpc::TPC_INVALID || order(candidate) < order(firstAlternative)) {
            firstAlternative = candidate;
        }
        if ((tpc == origin || order(tpc) < order(candidate))
            && (next == Tpc::TPC_INVALID || order(candidate) < order(next))) {
            next = candidate;
        }
    }
    if (next != Tpc::TPC_INVALID) {
        return next;
    }
    return isEnharmonicCycleSpelling(origin) || firstAlternative == Tpc::TPC_INVALID ? origin : firstAlternative;
}
