// SPDX-License-Identifier: GPL-3.0-only
#include <iostream>
#include <algorithm>
#include "spellingoptimizer.cpp"
using namespace mu::engraving;
using namespace mu::engraving::spelling;
int main() {
    // TPCs from bottom to top. G#7, C# major, G# major, Gb7, Cb major, Fb major.
    std::vector<Spelling> refs={{22,26,23,20},{21,25,22},{22,26,23},{8,12,9,6},{7,11,8},{6,10,7}};
    for(int mode=0;mode<4;++mode){
    if(mode) refs={{23,27,24},{24,28,25},{8,5,9},{7,4,8}}; // D# A# major, Gb Cb minor
    for(int w=0;w<=40;++w) {
        int ok=0,total=0,bs=0,bsTotal=0;
        for(auto ref:refs) for(int key:{-3,0,3}) for(int depth:{1,4,8}) {
            Event prev{Key(key),{}}, e{Key(key),{}};
            int m=47;
            for(int t:ref){
                do ++m; while((m-7*(t-14))%12);
                prev.notes.push_back({m,t});
            }
            Context ctx;
            ctx.previous.push_back(prev);
            for(int i=1;i<depth;++i) ctx.previous.push_back({Key(key),{{60,14},{64,18},{67,15}}});
            Settings s{mode!=2,true};
            repeatWeight=w/10.0;
            Spelling out;
            for(auto p:prev.notes){
                e.notes.push_back({p.pitch,(7*p.pitch+15-key)%12+11+key});
                // Mode 3 adds only the corrected chord to the normal choices.
                if(mode==3 && e.notes.size()==ref.size()){
                    auto layer=candidates(e,s,Search::AUTOMATIC);
                    Settings loose=s; loose.forbidDoubles=false;
                    auto extra=candidates(e,loose,Search::AUTOMATIC);
                    for(auto c:extra.choices) if(c.tpcs==ref) layer.choices.push_back(c);
                    addVotes(layer,{e},0,ctx);
                    addContext(layer,e,ctx,s);
                    out=std::min_element(layer.choices.begin(),layer.choices.end(),
                        [](auto& a,auto& b){return a.cost<b.cost;})->tpcs;
                } else out=optimize({e},s,ctx).at(0);
                for(size_t j=0;j<out.size();++j)e.notes[j].tpc=out[j];
            }
            ok+=out==ref; ++total;
            if(ref[0]==22 && ref.size()==4){bs+=out[1]==26;++bsTotal;}
        }
        std::cout<<mode<<","<<repeatWeight<<","<<bs<<","<<bsTotal<<","<<ok<<","<<total<<"\n";
    }
}
}
