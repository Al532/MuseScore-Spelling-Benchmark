#define main original_main
#include "moteur/replay.cpp"
#undef main
#include <map>
#include <fstream>
#include <cassert>
using namespace std;
struct NoteX{int m,r,id,tie,s[2][3];};
struct G{int b,v,o,cut,k;vector<NoteX> ns;};
struct ScoreX{
 int n=0,single=0,chord=0,j=0,miss=0;
 void add(const G&g,const Event&e,const Context&ctx,int stock=-1){
  Spelling ref,t;
  int presses=0;
  for(auto q:g.ns)if(!q.tie){
   int a=e.notes[ref.size()].tpc;ref.push_back(q.r);t.push_back(a);++n;
   if(a==q.r)continue;
   (e.notes.size()==1?single:chord)++;
   int b=stock<0?nextSingleEnharmonic(a,a):q.s[stock][1];
   int c=stock<0?nextSingleEnharmonic(b,a):q.s[stock][2];
   presses+=b==q.r?1:c==q.r?2:10000;
  }
  if(presses&&stock<0&&ref.size()>1){
   auto alts=alternatives(e,Settings{},ctx);if(alts.empty())alts.push_back(fallback(t));
   for(int i=0;i<3&&i<int(alts.size());i++)if(alts[i]==ref)presses=min(presses,i+1);
  }
  if(presses>=10000)miss++;else j+=presses;
 }
 void print(){cout<<" "<<n<<" "<<single<<" "<<chord<<" "<<j<<" "<<miss;}
};
void model(string s){if(s=="Base")unsetenv("MODEL");else setenv("MODEL",s.c_str(),1);}
int main(int argc,char** argv){
 ifstream in(argv[1]);int size;in>>size;vector<G>a(size);int maxid=0;
 map<pair<int,int>,vector<int>>phr;map<int,int> nxt;vector<int> nextidx(size,-1);
 for(int i=0;i<size;i++){
  auto&g=a[i];int n;in>>g.b>>g.v>>g.o>>g.cut>>g.k>>n;g.ns.resize(n);bool newnote=false;
  for(auto&q:g.ns){in>>q.m>>q.r>>q.id>>q.tie;for(auto&r:q.s)for(int&x:r)in>>x;
   maxid=max(maxid,q.id);newnote|=!q.tie;}
  if(newnote)phr[{g.v,g.cut}].push_back(i);
 }
 assert(in);
 for(int i=size-1;i>=0;i--){auto&g=a[i];if(nxt.count(g.v)&&a[nxt[g.v]].cut==g.cut)nextidx[i]=nxt[g.v];if(!g.o)nxt[g.v]=i;}
 auto event=[](const G&g,const vector<int>&s,bool all){Event e{Key(g.k),{}};for(auto q:g.ns)if(all||!q.tie)e.notes.push_back({q.m,s.empty()?q.r:s[q.id]});return e;};
 for(int h=0;h<2;h++){
  ScoreX st;for(auto&g:a){Event e{Key(g.k),{}};for(auto q:g.ns)if(!q.tie)e.notes.push_back({q.m,q.s[h][0]});st.add(g,e,{},h);}
  cout<<"Standard"<<h;st.print();cout<<endl;
 }
 for(int rare=0;rare<=1;rare++){
  if(rare){setenv("RARE","1",1);setenv("LIMIT","6",1);}else unsetenv("RARE");
  for(string mode:{"Base","Centre","Vote"}){
   model(mode);ScoreX direct;vector<int>raw(maxid+1),s(maxid+1);int errors=0;
   for(int live=0;live<2;live++){
    map<int,vector<pair<int,Event>>> hist;
    for(auto&g:a){
     Context ctx;auto&hs=hist[g.v];for(auto it=hs.rbegin();it!=hs.rend()&&it->first>=g.b-1;it++)ctx.previous.push_back(it->second);
     Event e{Key(g.k),{}};bool held=any_of(g.ns.begin(),g.ns.end(),[](auto q){return q.tie;});
     for(auto q:g.ns)if(!q.tie){
      e.notes.push_back({q.m,q.s[0][0]});if(held)continue;
      bool octave=all_of(e.notes.begin(),e.notes.end(),[&](auto x){return x.pitch%12==q.m%12;});
      for(auto&x:e.notes)x.fixed=octave && (&x != &e.notes.back());
      auto y=optimize({e},Settings{},ctx)[0];int j=0;for(auto&x:e.notes){x.tpc=y[j++];x.fixed=false;}
     }
     if(!live){int j=0;for(auto q:g.ns)if(!q.tie){raw[q.id]=e.notes[j++].tpc;errors+=raw[q.id]!=q.r;}}
     else if(!e.notes.empty()){
      if(held){for(auto q:g.ns)if(!q.tie){Event one{Key(g.k),{{q.m,q.s[0][0]}}};G tmp=g;tmp.ns={q};ScoreX z;z.add(tmp,one,{});direct.n++;direct.j+=z.j;direct.miss+=z.miss;(e.notes.size()==1?direct.single:direct.chord)+=z.single;}}
      else direct.add(g,e,ctx);
     }
     if(!g.o)hs.push_back({g.b,live?event(g,{},true):event(g,raw,true)});
    }
   }
   for(string name:{"Base","Centre","Vote"}){
    if(mode!=name&&!(mode=="Base"))continue;model(name);
    for(auto&pair:phr){vector<Event> ev;for(int i:pair.second)ev.push_back(event(a[i],raw,false));
     auto y=optimize(ev,Settings{});int l=0;for(int i:pair.second){int j=0;for(auto q:a[i].ns)if(!q.tie)s[q.id]=y[l][j++];l++;}}
    ScoreX global;map<int,vector<int>>hist;
    for(int i=0;i<size;i++){auto&g=a[i];auto&hs=hist[g.v];Context ctx;auto e=event(g,s,false);
     if(e.notes.size()>1){for(auto it=hs.rbegin();it!=hs.rend()&&a[*it].b>=g.b-1;it++)ctx.previous.push_back(event(a[*it],{},true));
     if(nextidx[i]>=0)ctx.next.push_back(event(a[nextidx[i]],s,true));}
     global.add(g,e,ctx);if(!g.o)hs.push_back(i);}
    cout<<name<<(mode!=name?(rare?"-Fixe":"-Identique"):rare?"-6":"");direct.print();cout<<" "<<errors;global.print();cout<<endl;
   }
  }
 }
}
