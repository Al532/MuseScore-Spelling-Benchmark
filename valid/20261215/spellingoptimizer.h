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

#pragma once

#include "pitchspelling.h"

namespace mu::engraving::spelling {
struct Settings {
    // Only the two spelling preferences belong to the score.
    bool forbidDoubles = false;
    bool avoidRare = false;

    // Internal weights shared by live input, Optimize and chord alternatives.
    int homonymPenalty = 4;
    double keyInfluence = 0.5;
    int keyWeight = 4;
    int intervalWeight = 1;
    int rarePenalty = 5;
};

struct Pitch {
    int pitch;
    int tpc;
    bool fixed = false;
};

// One attack in a single voice, in either concert or written pitch.
struct Event {
    Key key;
    std::vector<Pitch> notes;
    bool startsAfterRest = false; // Restart both PS13 windows, keeping the local path continuous.
};

using Spelling = std::vector<int>;

// One result per event, in the same order as the input notes. In live input
// only the new attack is mutable. Its surrounding score is fixed evidence.
struct Context {
    std::vector<Event> previous; // most recent first
    std::vector<Event> next;
};

std::vector<Spelling> optimize(const std::vector<Event>& events, const Settings& settings, const Context& context = {});
// One local search per section with two PS13 windows per phrase. Never used for live input.
std::vector<Spelling> optimizeGlobal(const std::vector<Event>& events, const Settings& settings);
std::vector<Spelling> alternatives(const Event& event, const Settings& settings, const Context& context);
}

