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

// Prefer harmonic coherence, then preserve common tones in symmetric
// chords. The melodic path breaks ties before the final spelling preferences.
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
    return settings.avoidRare && rare ? atoi(getenv("RARE")) : 0;
}

Layer candidates(const Event& event, const Settings& settings, bool manual)
{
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
    const int low = settings.forbidDoubles || manual ? TPC_F_B : TPC_F_BB;
    const int high = settings.forbidDoubles || manual ? TPC_B_S : TPC_B_SS;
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
            {int d=std::abs(tpc-15-int(event.key)); int r=readability(tpc,settings); if(r==1 && d<=atoi(getenv("LIMIT")))r=0; penalty+=r;}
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
        } else {
            // Treat the three-note subset like a diminished seventh. Resolve
            // its actual span only after considering melodic continuity.
            cost.harmony = (diminished && count == 3 ? 9 : cost.span) + penalty;
            cost.distance = std::abs((first + last) / 2.0 - target);
            if (!manual) {
                cost.changes = 0;
            }
        }
        if(!manual && getenv("SOFT")) {cost.melody+=atof(getenv("SOFT"))*cost.harmony;cost.harmony=0;}
        // Harmony is the leading, purely local term. Prune strictly worse
        // cuts before building edges. J still needs the non-winning choices.
        if (!manual && !layer.choices.empty()) {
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
}

std::vector<Spelling> optimize(const std::vector<Event>& events, const Settings& settings, const Context& context)
{
    if (events.empty()) {
        return {};
    }
    std::vector<Layer> layers;
    layers.reserve(events.size());
    for (size_t i = 0; i < events.size(); ++i) {
        Layer& layer = layers.emplace_back(candidates(events[i], settings, false));
        if(const char* variant=getenv("MODEL")){
            int hist[12]={}, total=0, sum=0;
            const auto& e=events[i];
            int lo=11+int(e.key);
            auto add=[&](const Event& x){
                for(auto p:x.notes){
                    ++hist[p.pitch%12]; ++total;
                    sum+=lo+residue(14+7*p.pitch-lo);
                }
            };
            for(size_t d=1;d<=16;d++){
                if(i>=d)add(events[i-d]);
                if(i+d<events.size())add(events[i+d]);
                if(d<=context.previous.size())add(context.previous[d-1]);
            }
            if(total)for(auto& c:layer.choices){
                double score=0;
                for(int t:c.tpcs){
                    if(*variant=='C')score+=std::abs(t-double(sum)/total)/12;
                    else for(int pc=0;pc<12;pc++){
                        int tonic=lo+residue(14+7*pc-lo);
                        const int delta[]={0,-5,2,-3,4,-1,6,1,-4,3,-2,5};
                        if(t!=tonic+delta[residue(7*(t-tonic))])score+=double(hist[pc])/total;
                    }
                }
                c.cost.melody+=score/c.tpcs.size();
            }
        }
        if (events.size() == 1) {
            addContext(layer, events[i], context, settings);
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

std::vector<Spelling> alternatives(const Event& event, const Settings& settings, const Context& context)
{
    Layer layer = candidates(event, settings, true);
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
