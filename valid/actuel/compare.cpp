// SPDX-License-Identifier: GPL-3.0-only
// Adapter for non-transposing piano, without Qt or the MuseScore UI.
#include "spellingoptimizer.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <tuple>
using namespace mu::engraving;
using namespace mu::engraving::spelling;
#include "cycle.inc"

static Spelling fallback(const Spelling &current) {
    // Same fallback cost as score.cpp chordEnharmonicDelta for piano.
    Spelling best;
    std::pair<int, int> score{100000, 0};
    for (int delta : {-12, 12}) {
        Spelling candidate;
        std::pair<int, int> cost{};
        for (int t : current) {
            if (!isEnharmonicCycleSpelling(t + delta))
                break;
            int a = int(tpc2alter(t + delta));
            cost.first += std::abs(a) == 2;
            cost.second += a * a;
            candidate.push_back(t + delta);
        }
        if (candidate.size() == current.size() && cost < score) {
            score = cost;
            best = candidate;
        }
    }
    return best;
}
#include <cassert>
#include <fstream>
#include <map>
using namespace std;
struct NoteX {
    int m, r, id, tie, initial;
};
struct G {
    int b, v, o, cut, section, k;
    vector<NoteX> ns;
};
Settings options;
ofstream audit;
struct ScoreX {
    const char* stage;
    int now = 0, gain = 0, loss = 0, better = 0, worse = 0;
    int n = 0, single = 0, chord = 0, j = 0, miss = 0;
    void add(const G &g, const Event &e, const Context &ctx) {
        Spelling ref, t, first;
        int presses = 0, updated = 0;
        for (auto q : g.ns)
            if (!q.tie) {
                int a = e.notes[ref.size()].tpc;
                ref.push_back(q.r);
                t.push_back(a);
                ++n;
                if (a == q.r)
                    continue;
                (e.notes.size() == 1 ? single : chord)++;
                int b = nextSingleEnharmonic(a, a);
                int c = nextSingleEnharmonic(b, a);
                Event one{e.key, {{q.m, a}}};
                auto choices = alternatives(one, options, ctx);
                first.push_back(choices.empty() ? a : choices[0][0]);
                int pos = 10000;
                for (int i = 0; i < int(choices.size()); i++)
                    if (choices[i][0] == q.r)
                        pos = i + 1;
                updated += pos;
                presses += b == q.r ? 1 : c == q.r ? 2 : 10000;
            }
        const int byNote = updated;
        int chordRank = 0;
        if (presses && ref.size() > 1) {
            auto alts = alternatives(e, options, ctx);
            if (alts.empty())
                alts.push_back(fallback(t));
            for (int i = 0; i < 3 && i < int(alts.size()); i++)
                if (alts[i] == ref) {
                    chordRank = i + 1;
                    presses = min(presses, i + 1);
                    updated = min(updated, i + 1);
                }
        }
        if (!options.forbidDoubles && updated > 0) {
            audit << stage << ' ' << g.b << ' ' << g.v << ' ' << g.k << ' ' << presses << ' ' << updated
                  << ' ' << byNote << ' ' << chordRank;
            for (const auto& list : {t, ref, first}) {
                audit << ' ';
                for (int value : list) audit << value << ',';
            }
            audit << '\n';
        }
        assert((presses >= 10000) == (updated >= 10000));
        if (presses >= 10000)
            miss++;
        else {
            j += presses;
            now += updated;
            gain += max(0, presses - updated);
            loss += max(0, updated - presses);
            better += presses > updated;
            worse += presses < updated;
        }
    }
    void print() {
        cout << " " << n << " " << single << " " << chord << " " << j << " " << miss << " " << now << " "
             << gain << " " << loss << " " << better << " " << worse;
    }
};
int main(int argc, char **argv) {
    if (argc != 2)
        return 2;
    ifstream in(argv[1]);
    audit.open(string(argv[1]) + ".audit");
    if (!audit) return 4;
    int size;
    if (!(in >> size) || size < 1)
        return 3;
    vector<G> a(size);
    int maxid = 0;
    map<pair<int, int>, vector<int>> phr;
    map<int, int> nxt;
    vector<int> nextidx(size, -1);
    for (int i = 0; i < size; i++) {
        auto &g = a[i];
        int n;
        in >> g.b >> g.v >> g.o >> g.cut >> g.section >> g.k >> n;
        g.ns.resize(n);
        bool newnote = false;
        for (auto &q : g.ns) {
            in >> q.m >> q.r >> q.id >> q.tie;
            q.initial = (7 * q.m + 26 - (11 + g.k)) % 12 + 11 + g.k; // pitch2tpc, Prefer::NEAREST

            maxid = max(maxid, q.id);
            newnote |= !q.tie;
        }
        if (newnote)
            phr[{g.v, g.section}].push_back(i);
    }
    assert(in);
    for (int i = size - 1; i >= 0; i--) {
        auto &g = a[i];
        if (nxt.count(g.v) && a[nxt[g.v]].cut == g.cut)
            nextidx[i] = nxt[g.v];
        if (!g.o)
            nxt[g.v] = i;
    }
    auto event = [](const G &g, const vector<int> &s, bool all) {
        Event e{Key(g.k), {}};
        for (auto q : g.ns)
            if (all || !q.tie)
                e.notes.push_back({q.m, s.empty() ? q.r : s[q.id]});
        return e;
    };
    for (int rare = 0; rare <= 1; rare++) {

        {
            options = {bool(rare), bool(rare)};
            ScoreX direct{"direct"};
            vector<int> raw(maxid + 1), s(maxid + 1);
            // Raw input feeds Optimize. Only the live pass uses previously corrected attacks.
            for (int live = 0; live < 2; live++) {
                map<int, vector<pair<int, Event>>> hist;
                for (auto &g : a) {
                    Context ctx;
                    auto &hs = hist[g.v];
                    for (auto it = hs.rbegin(); it != hs.rend() && it->first >= g.b - 1; it++)
                        ctx.previous.push_back(it->second);
                    Event e{Key(g.k), {}};
                    bool held = any_of(g.ns.begin(), g.ns.end(), [](auto q) { return q.tie; });
                    for (auto q : g.ns)
                        if (!q.tie) {
                            e.notes.push_back({q.m, q.initial});
                            if (held)
                                continue;
                            bool octave = all_of(e.notes.begin(), e.notes.end(),
                                                 [&](auto x) { return x.pitch % 12 == q.m % 12; });
                            for (auto &x : e.notes)
                                x.fixed = octave && (&x != &e.notes.back());
                            auto y = optimize({e}, options, ctx)[0];
                            int j = 0;
                            for (auto &x : e.notes) {
                                x.tpc = y[j++];
                                x.fixed = false;
                            }
                        }
                    if (!live) {
                        int j = 0;
                        for (auto q : g.ns)
                            if (!q.tie) {
                                raw[q.id] = e.notes[j++].tpc;
                            }
                    } else if (!e.notes.empty()) {
                        if (held) {
                            for (auto q : g.ns)
                                if (!q.tie) {
                                    Event one{Key(g.k), {{q.m, q.initial}}};
                                    G tmp = g;
                                    tmp.ns = {q};
                                    direct.add(tmp, one, ctx);
                                }
                        } else
                            direct.add(g, e, ctx);
                    }
                    if (!g.o)
                        hs.push_back({g.b, live ? event(g, {}, true) : event(g, raw, true)});
                }
            }

            // Repeat boundaries split paths. Rests restart PS13 windows only.
            for (auto &pair : phr) {
                vector<Event> ev;
                int prev = -1;
                for (int i : pair.second) {
                    ev.push_back(event(a[i], raw, false));
                    ev.back().startsAfterRest = prev >= 0 && prev != a[i].cut;
                    prev = a[i].cut;
                }
                auto y = optimizeGlobal(ev, options);
                int l = 0;
                for (int i : pair.second) {
                    int j = 0;
                    for (auto q : a[i].ns)
                        if (!q.tie)
                            s[q.id] = y[l][j++];
                    l++;
                }
            }
            // Correct left to right after Optimize. Look ahead using the uncorrected path.
            ScoreX global{"global"};
            map<int, vector<int>> hist;
            for (int i = 0; i < size; i++) {
                auto &g = a[i];
                auto &hs = hist[g.v];
                Context ctx;
                auto e = event(g, s, false);
                if (!e.notes.empty()) {
                    for (auto it = hs.rbegin(); it != hs.rend() && a[*it].b >= g.b - 1; it++)
                        ctx.previous.push_back(event(a[*it], {}, true));
                    if (nextidx[i] >= 0)
                        ctx.next.push_back(event(a[nextidx[i]], s, true));
                }
                global.add(g, e, ctx);
                if (!g.o)
                    hs.push_back(i);
            }
            cout << rare << " direct";
            direct.print();
            cout << endl;
            cout << rare << " global";
            global.print();
            cout << endl;
        }
    }
}
