// SPDX-License-Identifier: GPL-3.0-only
// Adapter for non-transposing piano, without Qt or the MuseScore UI.
#include "spellingoptimizer.h"
#include <iostream>
#include <tuple>
#include <algorithm>
#include <limits>
#include <cmath>
using namespace mu::engraving;
using namespace mu::engraving::spelling;
#include "cycle.inc"

static void emit(const Spelling& x) {
    for (int v:x) std::cout << v << ' ';
    std::cout << '|';
}
static Spelling fallback(const Spelling& current) {
    // Same fallback cost as score.cpp chordEnharmonicDelta for piano.
    Spelling best;
    std::pair<int,int> score {100000,0};
    for (int delta:{-12,12}) {
        Spelling candidate;
        std::pair<int,int> cost {};
        for (int t:current) {
            if (!isEnharmonicCycleSpelling(t+delta)) break;
            int a=int(tpc2alter(t+delta));
            cost.first+=std::abs(a)==2; cost.second+=a*a;
            candidate.push_back(t+delta);
        }
        if (candidate.size()==current.size() && cost<score) {score=cost;best=candidate;}
    }
    return best;
}
int main(int argc,char**argv) {
    Settings options;
    if(argc>1) options.intervalWeight=std::stoi(argv[1]);
    if(argc>2) options.homonymPenalty=std::stoi(argv[2]);
    int key,n,history,prefix;
    while(std::cin >> key >> n >> history >> prefix) {
        if (key < -7 || key>7 || n<1 || n>128 || history<0) return 2;
        Event e {Key(key),{}};
        Context ctx;
        for(int i=0,m;i<n;++i) {
            if(!(std::cin>>m) || m<0 || m>127) return 3;
            // pitch2tpc, Prefer::NEAREST. No MusicXML spelling is available here.
            e.notes.push_back({m,(7*m+26-(11+key))%12+11+key});
        }
        for(int i=0;i<prefix;++i) {
            if(i>=n-1 || !(std::cin>>e.notes[i].tpc)) return 6;
        }
        bool octave=std::all_of(e.notes.begin(),e.notes.end(),[&](auto x){
            return x.pitch%12==e.notes.back().pitch%12;
        });
        if(octave) for(int i=0;i<prefix;++i) e.notes[i].fixed=true;
        for(int j=0;j<history;++j) {
            int k,count;
            if(!(std::cin>>k>>count) || count<=0) return 4;
            Event neighbor {Key(k),{}};
            for(int i=0,m,t;i<count;++i) {
                if(!(std::cin>>m>>t) || t<TPC_MIN || t>TPC_MAX || (t-14-7*m)%12) return 5;
                neighbor.notes.push_back({m,t});
            }
            ctx.previous.push_back(neighbor);
        }
        Spelling initial=optimize({e},options,ctx).at(0);
        emit(initial);
        for(int i=0;i<n;++i) { e.notes[i].tpc=initial[i]; e.notes[i].fixed=false; }
        if(n>1) {
            auto a=alternatives(e,options,ctx);
            if(a.empty()) {
                auto x=fallback(initial);
                if(!x.empty()) emit(x);
            } else {
                for(size_t j=0;j<std::min<size_t>(3,a.size());++j) emit(a[j]);
            }
        }
        std::cout << ':';
        // Emit the single-note J cycles, also for manual repairs of chords.
        for(int t=TPC_F_BB;t<=TPC_B_SS;++t)
            std::cout << nextSingleEnharmonic(t,t) << ' ' << nextSingleEnharmonic(nextSingleEnharmonic(t,t),t) << ' ';
        std::cout << std::endl;
    }
    return 0;
}
