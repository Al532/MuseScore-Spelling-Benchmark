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

#include "spellingoptimizer.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <tuple>

namespace mu::engraving {
static constexpr int intervalPenalty[13] = {
    0, 0, 0, 0, 0, 0, 1, 3, 1, 1, 1, 3, 3
};

//---------------------------------------------------------
//   enharmonicSpelling
//---------------------------------------------------------

static const int enharmonicSpelling[15][34] = {
    {
//Ces f  c  g  d  a  e  b
        1, 1, 1, 1, 1, 1,  // bb
        0, 0, 0, 0, 0, 0, 0, // b
        1, 1, 1, 1, 1, 1, 1,
        1, 1, 1, 1, 1, 1, 1, // #
        1, 1, 1, 1, 1, 1, 1 // ##
    },
    {
//Ges f  c  g  d  a  e  b
        1, 1, 1, 1, 1, 1,  // bb
        1, 0, 0, 0, 0, 0, 0, // b
        0, 1, 1, 1, 1, 1, 1,
        1, 1, 1, 1, 1, 1, 1, // #
        1, 1, 1, 1, 1, 1, 1 // ##
    },
    {
//Des f  c  g  d  a  e  b
        1, 1, 1, 1, 1, 1,  // bb
        1, 1, 0, 0, 0, 0, 0, // b
        0, 0, 1, 1, 1, 1, 1,
        1, 1, 1, 1, 1, 1, 1, // #
        1, 1, 1, 1, 1, 1, 1 // ##
    },
    {
//As  f  c  g  d  a  e  b
        1, 1, 1, 1, 1, 1,  // bb
        1, 1, 0, 0, 0, 0, 0, // b
        0, 0, 0, 1, 1, 1, 1,
        0, 1, 1, 1, 1, 1, 1, // #
        1, 1, 1, 1, 1, 1, 1 // ##
    },
    {
//Es  f  c  g  d  a  e  b
        1, 1, 1, 1, 1, 1,  // bb
        1, 1, 0, 0, 0, 0, 0, // b
        0, 0, 0, 0, 1, 1, 1,
        0, 0, 1, 1, 1, 1, 1, // #
        1, 1, 1, 1, 1, 1, 1 // ##
    },
    {
//Bb  f  c  g  d  a  e  b
        1, 1, 1, 1, 1, 1,  // bb
        1, 1, 0, 0, 0, 0, 0, // b
        0, 0, 0, 0, 0, 1, 1,
        1, 0, 0, 1, 1, 1, 1, // #     // (ws) penalty for f#
        1, 1, 1, 1, 1, 1, 1 // ##
    },
    {
//F   f  c  g  d  a  e  b           // extra penalty for a# b
        1, 1, 1, 1, 1, 1,  // bb
        1, 1, 0, 0, 0, 0, 0, // b
        0, 0, 0, 0, 0, 0, 1,
        0, 0, 0, 0, 1, 1, 1, // #
        1, 1, 1, 1, 1, 1, 1 // ##
    },
    {
//C   f  c  g  d  a  e  b
        1, 1, 1, 1, 1, 1,  // bb
        1, 1, 0, 0, 0, 0, 0, // b
        0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 1, 1, // #
        1, 1, 1, 1, 1, 1, 1 // ##
    },
    {
//G   f  c  g  d  a  e  b
        1, 1, 1, 1, 1, 1,  // bb
        1, 1, 1, 0, 0, 0, 0, // b
        1, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 1, 1, // #
        1, 1, 1, 1, 1, 1, 1 // ##
    },
    {
//D   f  c  g  d  a  e  b
        1, 1, 1, 1, 1, 1,  // bb
        1, 1, 1, 1, 0, 0, 0, // b
        1, 1, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 1, 1, // #
        1, 1, 1, 1, 1, 1, 1 // ##
    },
    {
//A   f  c  g  d  a  e  b
        1, 1, 1, 1, 1, 1,  // bb
        1, 1, 1, 1, 1, 0, 0, // b
        1, 1, 1, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 1, 1, // #
        1, 1, 1, 1, 1, 1, 1 // ##
    },
    {
//E   f  c  g  d  a  e  b
        1, 1, 1, 1, 1, 1,  // bb
        1, 1, 1, 1, 1, 1, 0, // b
        1, 1, 1, 1, 0, 0, 0,
        0, 0, 0, 0, 0, 1, 1, // #
        0, 0, 1, 1, 1, 1, 1 // ##
    },
    {
//H   f  c  g  d  a  e  b
        1, 1, 1, 1, 1, 1,  // bb
        1, 1, 1, 1, 1, 1, 1, // b
        1, 1, 1, 1, 1, 0, 0,
        0, 0, 0, 0, 0, 1, 1, // #
        1, 1, 1, 1, 1, 1, 1 // ##
    },
    {
//Fis f  c  g  d  a  e  b
        1, 1, 1, 1, 1, 1,  // bb
        1, 1, 1, 1, 1, 1, 1, // b
        100, 1, 1, 1, 1, 1, 0,
        0, 0, 0, 0, 0, 0, 0, // #
        0, 1, 1, 1, 1, 1, 1 // ##
    },
    {
//Cis f  c  g  d  a  e  b
        1, 1, 1, 1, 1, 1,  // bb
        1, 1, 0, 0, 0, 0, 0, // b  //Fis
        100, 1, 1, 1, 1, 0, 0,
        0, 0, 0, 0, 0, 0, 0, // #
        0, 0, 1, 1, 1, 1, 1 // ##
    }
};

//---------------------------------------------------------
//   penalty
//---------------------------------------------------------

static int spellingIntervalPenalty(int firstTpc, int secondTpc)
{
    const int distance = firstTpc > secondTpc ? firstTpc - secondTpc : secondTpc - firstTpc;
    return distance > 12 ? 3 : intervalPenalty[distance];
}

int bestEnharmonicFit(const std::vector<int> tpcs, Key key)
{
    int keyIndex = int(key) - int(Key::MIN);
    if (keyIndex < 0 || keyIndex >= int(Key::NUM_OF)) {
        return tpcs.front();
    }

    // Highest penalty in enharmonicSpelling available (100) + 1
    int bestPenalty = 101;
    int closestTpc = Tpc::TPC_INVALID;

    for (int tpc : tpcs) {
        if (tpc == Tpc::TPC_INVALID) {
            continue;
        }

        int lof = tpc - Tpc::TPC_MIN;
        if (lof < 0 || lof >= 34) {
            continue;
        }

        int penalty = enharmonicSpelling[keyIndex][lof];

        if (penalty < bestPenalty) {
            bestPenalty = penalty;
            closestTpc = tpc;
        }
    }

    return closestTpc;
}

namespace spelling {
namespace {
int residue(int tpc)
{
    return (tpc % TPC_DELTA_ENHARMONIC + TPC_DELTA_ENHARMONIC) % TPC_DELTA_ENHARMONIC;
}

// Automatic search folds harmony into the melodic cost, keeping common
// tones in symmetric chords first. Manual alternatives rank harmony first.
struct Cost {
    double harmony = 0;
    int common = 0;
    double melody = 0;
    int changes = 0;
    int span = 0;
    double distance = 0;

    auto order() const { return std::tie(harmony, common, melody, changes, span, distance); }
    bool operator<(const Cost& other) const { return order() < other.order(); }

    Cost operator+(const Cost& b) const
    {
        return { harmony + b.harmony, common + b.common, melody + b.melody,
                 changes + b.changes, span + b.span, distance + b.distance };
    }
};

struct Choice {
    Spelling tpcs;
    Cost cost;
    size_t parent = 0;
};

struct Layer {
    std::vector<Choice> choices;
    bool symmetric = false;
};

int readability(int tpc, const Settings& settings)
{
    if (tpc < TPC_F_B || tpc > TPC_B_S) {
        return 2;
    }
    const bool rare = tpc == TPC_E_S || tpc == TPC_B_S || tpc == TPC_F_B || tpc == TPC_C_B;
    return settings.avoidRare && rare ? settings.rarePenalty : 0;
}

enum class Search { AUTOMATIC, VIRTUAL_CHORD, MANUAL };

Layer candidates(const Event& event, const Settings& settings, Search search)
{
    const bool manual = search == Search::MANUAL;
    Layer layer;
    std::array<bool, TPC_DELTA_ENHARMONIC> present {};
    Spelling current;
    bool fixed = true;
    for (const Pitch& note : event.notes) {
        current.push_back(note.tpc);
        present[residue(note.tpc)] = true;
        fixed &= note.fixed;
    }
    if (fixed || event.key < Key::MIN || event.key > Key::MAX
        || std::any_of(current.begin(), current.end(), [](int tpc) { return tpc < TPC_MIN || tpc > TPC_MAX; })) {
        layer.choices.push_back({ current, {} });
        return layer;
    }

    const int count = int(std::count(present.begin(), present.end(), true));
    // A consistent, admissible fixed spelling constrains a pure octave
    // doubling even when the key table strongly prefers its enharmonic.
    if (count == 1) {
        const auto anchor = std::find_if(event.notes.begin(), event.notes.end(), [](const Pitch& n) { return n.fixed; });
        if (anchor != event.notes.end() && anchor->tpc >= (settings.forbidDoubles ? TPC_F_B : TPC_F_BB)
            && anchor->tpc <= (settings.forbidDoubles ? TPC_B_S : TPC_B_SS)
            && std::all_of(event.notes.begin(), event.notes.end(), [anchor](const Pitch& n) {
                return !n.fixed || n.tpc == anchor->tpc;
            })) {
            layer.choices.push_back({ Spelling(current.size(), anchor->tpc), {} });
            return layer;
        }
    }
    const int root = residue(current.front());
    bool diminished = true;
    bool augmented = true;
    for (int i = 0; i < TPC_DELTA_ENHARMONIC; ++i) {
        if (present[i]) {
            diminished &= (i - root) % 3 == 0;
            augmented &= (i - root) % 4 == 0;
        }
    }
    layer.symmetric = (count >= 3 && (diminished || augmented)) || (count == 2 && present[residue(root + 6)]);
    const double target = double(TPC_D) + int(event.key) * settings.keyInfluence;
    // Enumerate only distinct cuts of the circle of fifths, never the
    // Cartesian product of spellings. Octave doublings share one choice.
    // Explicit single-note cycling keeps its full range in either preset.
    // Chord alternatives still exclude doubles.
    const bool singleCycle = manual && event.notes.size() == 1;
    const int low = singleCycle ? TPC_G_BB : (settings.forbidDoubles || manual ? TPC_F_B : TPC_F_BB);
    const int high = singleCycle ? TPC_A_SS : (settings.forbidDoubles || manual ? TPC_B_S : TPC_B_SS);
    for (int start = low; start <= high; ++start) {
        if (!present[residue(start)]) {
            continue;
        }
        Choice choice;
        choice.tpcs.reserve(event.notes.size());
        std::array<bool, TPC_MAX - TPC_MIN + 1> used {};
        std::array<bool, TPC_DELTA_ENHARMONIC> changed {};
        int first = TPC_MAX;
        int last = TPC_MIN;
        int homonyms = 0;
        int penalty = 0;
        for (const Pitch& note : event.notes) {
            const int tpc = note.fixed ? note.tpc : start + residue(note.tpc - start);
            if (!note.fixed && tpc > high) {
                break;
            }
            choice.tpcs.push_back(tpc);
            changed[residue(tpc)] |= tpc != note.tpc;
            if (used[tpc - TPC_MIN]) {
                continue;
            }
            used[tpc - TPC_MIN] = true;
            first = std::min(first, tpc);
            last = std::max(last, tpc);
            for (int delta : { -TPC_DELTA_SEMITONE, TPC_DELTA_SEMITONE }) {
                if (tpc + delta >= TPC_MIN && tpc + delta <= TPC_MAX && used[tpc + delta - TPC_MIN]) {
                    ++homonyms;
                }
            }
            penalty += readability(tpc, settings);
        }
        if (choice.tpcs.size() != event.notes.size()) {
            continue;
        }
        if (std::any_of(layer.choices.begin(), layer.choices.end(), [&](const Choice& c) { return c.tpcs == choice.tpcs; })) {
            continue;
        }
        Cost& cost = choice.cost;
        cost.changes = int(std::count(changed.begin(), changed.end(), true));
        cost.span = last - first + settings.homonymPenalty * homonyms;
        if (count == 1) {
            // The historic key table starts at C double flat (TPC 0).
            const int keyCost = start < 0 ? 1 : enharmonicSpelling[int(event.key) - int(Key::MIN)][start];
            cost.melody = keyCost * settings.keyWeight + penalty;
            cost.harmony = cost.span;
            if (singleCycle) {
                // Manual cycling demotes doubles more strongly than rare singles.
                if (settings.forbidDoubles && (start < TPC_F_B || start > TPC_B_S)) {
                    cost.melody += 2 * settings.rarePenalty;
                }
                // Break equal melodic costs by proximity to the key on the circle of fifths.
                cost.distance = std::abs(start - target);
            }
        } else {
            // Treat the three-note subset like a diminished seventh. Resolve
            // its actual span only after considering melodic continuity.
            cost.harmony = (diminished && count == 3 ? 9 : cost.span) + penalty;
            cost.distance = std::abs((first + last) / 2.0 - target);
            if (!manual) {
                cost.changes = 0;
            }
        }
        if (search == Search::AUTOMATIC) {
            cost.melody += 0.5 * cost.harmony;
            cost.harmony = 0;
        }
        // Keep only the best harmonic cuts for the virtual chord.
        if (search == Search::VIRTUAL_CHORD && !layer.choices.empty()) {
            if (cost.harmony > layer.choices.front().cost.harmony) {
                continue;
            }
            if (cost.harmony < layer.choices.front().cost.harmony) {
                layer.choices.clear();
            }
        }
        layer.choices.push_back(std::move(choice));
    }
    return layer;
}

Spelling original(const Event& event)
{
    Spelling result;
    for (const Pitch& note : event.notes) {
        result.push_back(note.tpc);
    }
    return result;
}

// Join each note to the closest pitch in the neighboring attack. Equidistant
// neighbors share one vote. Compare common tones once per pitch class.
Cost connection(const Event& event, const Spelling& tpcs, const Event& neighbor, const Spelling& other, bool symmetric)
{
    Cost cost;
    std::array<bool, TPC_DELTA_ENHARMONIC> seen {};
    for (size_t i = 0; i < tpcs.size(); ++i) {
        const int pc = residue(tpcs[i]);
        int nearest = std::numeric_limits<int>::max();
        int sum = 0;
        int ties = 0;
        bool respelled = false;
        for (size_t j = 0; j < other.size(); ++j) {
            if (symmetric && event.key == neighbor.key && pc == residue(other[j]) && tpcs[i] != other[j]) {
                respelled = true;
            }
            const int distance = std::abs(event.notes[i].pitch - neighbor.notes[j].pitch);
            if (distance < nearest) {
                nearest = distance;
                sum = ties = 0;
            }
            if (distance == nearest) {
                sum += spellingIntervalPenalty(tpcs[i], other[j]);
                ++ties;
            }
        }
        if (!seen[pc] && respelled) {
            ++cost.common;
        }
        seen[pc] = true;
        if (ties) {
            cost.melody += double(sum) / ties;
        }
    }
    if (!tpcs.empty()) {
        cost.melody /= tpcs.size();
    }
    return cost;
}

void addContext(Layer& layer, const Event& event, const Context& context, const Settings& settings)
{
    const size_t count = context.previous.size() + context.next.size();
    if (!count || !settings.intervalWeight) {
        return;
    }
    for (const auto* side : { &context.previous, &context.next }) {
        for (size_t i = 0; i < side->size(); ++i) {
            const Event& neighbor = (*side)[i];
            const Spelling other = original(neighbor);
            for (Choice& c : layer.choices) {
                Cost cost = connection(event, c.tpcs, neighbor, other, layer.symmetric && i == 0);
                cost.melody *= double(settings.intervalWeight) / count;
                c.cost = c.cost + cost;
            }
        }
    }
}

// Local tonic votes use only MIDI pitches, projected onto the twelve
// consecutive fifths around the key signature.
void addVotes(Layer& layer, const std::vector<Event>& events, size_t i, const Context& context)
{
    std::array<int, 12> histogram {};
    int count = 0;
    const auto add = [&](const Event& e) {
        for (const Pitch& note : e.notes) {
            ++histogram[residue(note.pitch)];
            ++count;
        }
    };
    for (size_t d = 1; d <= 16; ++d) {
        if (d <= i) {
            add(events[i - d]);
        }
        if (i + d < events.size()) {
            add(events[i + d]);
        }
        if (d <= context.previous.size()) {
            add(context.previous[d - 1]);
        }
    }
    if (!count) {
        return;
    }
    const int low = TPC_E_B + int(events[i].key);
    constexpr int offset[] = { 0, -5, 2, -3, 4, -1, 6, 1, -4, 3, -2, 5 };
    for (Choice& c : layer.choices) {
        double score = 0;
        for (int t : c.tpcs) {
            for (int pc = 0; pc < 12; ++pc) {
                const int tonic = low + residue(TPC_C + 7 * pc - low);
                if (t != tonic + offset[residue(7 * (t - tonic))]) {
                    score += double(histogram[pc]) / count;
                }
            }
        }
        if (!c.tpcs.empty()) {
            c.cost.melody += score / c.tpcs.size();
        }
    }
}

// Treat a short monodic run as a chord. Earlier spellings are fixed,
// and successive notes may share a letter (e.g. B, B-flat, A).
void addHorizontalCost(Layer& layer, const Event& event, const Context& context, Settings settings)
{
    if (event.notes.size() != 1 || event.notes.front().fixed) {
        return;
    }
    Event chord = event;
    for (const Event& previous : context.previous) {
        if (chord.notes.size() >= 5 || previous.key != event.key || previous.notes.size() != 1) {
            break;
        }
        chord.notes.push_back(previous.notes.front());
        chord.notes.back().fixed = true;
    }
    if (chord.notes.size() < 3) {
        return;
    }
    settings.homonymPenalty = 0;
    const Layer best = candidates(chord, settings, Search::VIRTUAL_CHORD);
    for (Choice& c : layer.choices) {
        if (std::none_of(best.choices.begin(), best.choices.end(), [&](const Choice& b) {
            return b.tpcs.front() == c.tpcs.front();
        })) {
            c.cost.melody += 1;
        }
    }
}

// Live input only. The most recent spelling of each pitch class supersedes
// older evidence, even when the new spelling is ordinary.
void scoreLiveLayer(Layer& layer, const std::vector<Event>& events, const Context& context, const Settings& settings)
{
    const Event& event = events.front();
    std::array<int, TPC_DELTA_ENHARMONIC> recent;
    recent.fill(TPC_INVALID);
    for (const Event& previous : context.previous) {
        if (previous.key != event.key) {
            break;
        }
        for (const Pitch& note : previous.notes) {
            int& tpc = recent[residue(note.tpc)];
            if (tpc == TPC_INVALID) {
                tpc = note.tpc;
            }
        }
    }

    const Event* previous = context.previous.empty() ? nullptr : &context.previous.front();
    const bool repeated = previous && previous->key == event.key && event.notes.size() > 1
                          && previous->notes.size() == event.notes.size()
                          && std::equal(event.notes.begin(), event.notes.end(), previous->notes.begin(),
                                        [](const Pitch& a, const Pitch& b) { return a.pitch == b.pitch; });
    const auto isDouble = [](int tpc) { return tpc < TPC_F_B || tpc > TPC_B_S; };
    const bool reuseDouble = std::any_of(event.notes.begin(), event.notes.end(), [&](const Pitch& note) {
        const int tpc = recent[residue(note.tpc)];
        return tpc != TPC_INVALID && isDouble(tpc);
    });
    if (settings.forbidDoubles && reuseDouble) {
        Settings relaxed = settings;
        relaxed.forbidDoubles = false;
        Layer extra = candidates(event, relaxed, Search::AUTOMATIC);
        for (Choice& c : extra.choices) {
            // Never introduce an unrelated double accidental in the same chord.
            if (std::any_of(c.tpcs.begin(), c.tpcs.end(), isDouble)
                && std::all_of(c.tpcs.begin(), c.tpcs.end(), [&](int t) {
                return !isDouble(t) || recent[residue(t)] == t;
            })) {
                layer.choices.push_back(std::move(c));
            }
        }
    }

    addVotes(layer, events, 0, context);
    addHorizontalCost(layer, event, context, settings);
    addContext(layer, event, context, settings);

    constexpr double repeatPenalty = 2.2;
    const bool chord = std::any_of(event.notes.begin(), event.notes.end(), [&](const Pitch& n) {
        return residue(n.tpc) != residue(event.notes.front().tpc);
    });
    for (Choice& c : layer.choices) {
        std::array<bool, TPC_DELTA_ENHARMONIC> refunded {};
        for (size_t j = 0; j < c.tpcs.size(); ++j) {
            const int tpc = c.tpcs[j];
            const int pc = residue(tpc);
            if (repeated && tpc != previous->notes[j].tpc) {
                c.cost.melody += repeatPenalty;
            }
            // Mirror candidates(): chord harmony is weighted by 0.5 and
            // readability is charged only once for octave doublings.
            if (!refunded[pc] && recent[pc] == tpc) {
                c.cost.melody -= readability(tpc, settings) * (chord ? 0.5 : 1.0);
                refunded[pc] = true;
            }
        }
    }
}

// Meredith (2006), PS13 stage 1. Chroma and diatonic index zero are A.
// The post window includes the current note. Ties favour the lowest index.
Spelling ps13(const std::vector<int>& pitches, size_t pre, size_t post)
{
    constexpr int initial[] = { 0, 1, 1, 2, 2, 3, 4, 4, 5, 5, 6, 6 };
    constexpr int steps[] = { 0, 1, 1, 2, 2, 3, 3, 4, 5, 5, 6, 6 };
    constexpr int natural[] = { TPC_A, TPC_B, TPC_C, TPC_D, TPC_E, TPC_F, TPC_G };
    const int first = residue(pitches.front() - 21);
    std::array<int, 12> counts {};
    for (size_t j = 0; j < std::min(post, pitches.size()); ++j) {
        ++counts[residue(pitches[j] - 21)];
    }
    Spelling result;
    result.reserve(pitches.size());
    for (size_t i = 0; i < pitches.size(); ++i) {
        std::array<int, 7> votes {};
        for (int k = 0; k < 12; ++k) {
            const int tonic = initial[first] - steps[residue(first - k)];
            votes[(tonic + steps[residue(pitches[i] - 21 - k)] + 7) % 7] += counts[k];
        }
        const int letter = natural[std::max_element(votes.begin(), votes.end()) - votes.begin()];
        result.push_back(letter + 7 * (residue(pitches[i] - 7 * (letter - TPC_C) + 6) - 6));
        if (i >= pre) {
            --counts[residue(pitches[i - pre] - 21)];
        }
        if (i + post < pitches.size()) {
            ++counts[residue(pitches[i + post] - 21)];
        }
    }
    return result;
}
}

std::vector<Spelling> optimize(const std::vector<Event>& events, const Settings& settings, const Context& context)
{
    if (events.empty()) {
        return {};
    }
    std::vector<Layer> layers;
    layers.reserve(events.size());
    for (size_t i = 0; i < events.size(); ++i) {
        Layer& layer = layers.emplace_back(candidates(events[i], settings, Search::AUTOMATIC));
        if (events.size() == 1) {
            scoreLiveLayer(layer, events, context, settings);
        } else {
            addVotes(layer, events, i, context);
        }
        if (!i) {
            continue;
        }
        // Viterbi: retain the best prefix ending at each spelling. With K
        // candidates per attack there are O(N K²) edges and O(N K) states.
        const Layer& previous = layers[i - 1];
        for (Choice& c : layer.choices) {
            Cost best;
            for (size_t j = 0; j < previous.choices.size(); ++j) {
                const Choice& p = previous.choices[j];
                Cost total = p.cost;
                if (settings.intervalWeight) {
                    const bool symmetric = layer.symmetric || previous.symmetric;
                    Cost edge = connection(events[i], c.tpcs, events[i - 1], p.tpcs, symmetric);
                    Cost reverse = connection(events[i - 1], p.tpcs, events[i], c.tpcs, false);
                    edge.melody = (edge.melody + reverse.melody) * 0.5 * settings.intervalWeight;
                    total = total + edge;
                }
                if (!j || total < best) {
                    best = total;
                    c.parent = j;
                }
            }
            c.cost = c.cost + best;
        }
    }

    const auto& end = layers.back().choices;
    size_t index = std::min_element(end.begin(), end.end(), [](const Choice& a, const Choice& b) {
        return a.cost < b.cost;
    }) - end.begin();
    std::vector<Spelling> result(events.size());
    for (size_t i = layers.size(); i-- > 0;) {
        Choice& choice = layers[i].choices[index];
        result[i] = std::move(choice.tpcs);
        index = choice.parent;
    }
    return result;
}

static void applyPhraseConsensus(const std::vector<Event>& events, const Settings& settings,
                                 std::vector<Spelling>& path, size_t begin, size_t end)
{
    if (end - begin < 2) {
        return;
    }
    std::vector<int> pitches;
    for (size_t i = begin; i < end; ++i) {
        for (const Pitch& note : events[i].notes) {
            pitches.push_back(note.pitch);
        }
    }
    if (pitches.empty()) {
        return;
    }
    auto first = ps13(pitches, 10, 42);
    auto second = ps13(pitches, 33, 25);
    // PS13's first pitch can put an entire phrase on the wrong side of
    // the circle. Resolve this ambiguity against the local optimizer.
    const auto align = [&](Spelling& prediction) {
        int balance = 0;
        size_t k = 0;
        for (size_t i = begin; i < end; ++i) {
            for (int t : path[i]) {
                const int diff = t - prediction[k++];
                balance += (diff == 12) - (diff == -12);
            }
        }
        if (std::abs(balance) > int(pitches.size() / 2)) {
            for (int& t : prediction) {
                t += balance > 0 ? 12 : -12;
            }
        }
    };
    align(first);
    align(second);
    size_t k = 0;
    for (size_t i = begin; i < end; ++i) {
        Spelling proposed = path[i];
        for (size_t j = 0; j < proposed.size(); ++j, ++k) {
            const Pitch& note = events[i].notes[j];
            const int local = path[i][j];
            // The local path breaks ties. In short phrases even unanimous
            // windows can drift. Require support from the input spelling
            // or a simpler accidental before overriding the local path.
            const int t = first[k];
            const bool rareOrDouble = local < TPC_G_B || local > TPC_A_S;
            if (!note.fixed && t == second[k] && t >= TPC_G_B && t <= TPC_A_S
                && (t == note.tpc || rareOrDouble)) {
                proposed[j] = t;
            }
        }
        if (proposed != path[i]) {
            // A note-wise majority must still form a legal chord cut,
            // including octave doublings and any unselected notes.
            const Layer allowed = candidates(events[i], settings, Search::AUTOMATIC);
            if (std::any_of(allowed.choices.begin(), allowed.choices.end(), [&](const Choice& c) {
                return c.tpcs == proposed;
            })) {
                path[i] = std::move(proposed);
            }
        }
    }
}

std::vector<Spelling> optimizeGlobal(const std::vector<Event>& events, const Settings& settings)
{
    auto path = optimize(events, settings);
    size_t begin = 0;
    for (size_t i = 1; i <= events.size(); ++i) {
        if (i == events.size() || events[i].startsAfterRest) {
            applyPhraseConsensus(events, settings, path, begin, i);
            begin = i;
        }
    }
    return path;
}

std::vector<Spelling> alternatives(const Event& event, const Settings& settings, const Context& context)
{
    Layer layer = candidates(event, settings, Search::MANUAL);
    addContext(layer, event, context, settings);
    std::stable_sort(layer.choices.begin(), layer.choices.end(), [](const Choice& a, const Choice& b) {
        return a.cost < b.cost;
    });
    int minSpan = std::numeric_limits<int>::max();
    for (const Choice& c : layer.choices) {
        minSpan = std::min(minSpan, c.cost.span);
    }
    std::vector<Spelling> result;
    for (Choice& c : layer.choices) {
        if (c.cost.changes && c.cost.span <= minSpan + 3) {
            result.push_back(std::move(c.tpcs));
        }
    }
    return result;
}
}
}
