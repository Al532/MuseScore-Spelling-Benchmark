from pathlib import Path
import tempfile,subprocess
root=Path(__file__).resolve().parent
src=(root/'spellingoptimizer.cpp').read_text()
anchor='                c.cost = c.cost + cost;'
assert src.count(anchor)==1
patch="""
                if (side == &context.previous && i == 0 && event.key == neighbor.key
                    && event.notes.size() > 1 && event.notes.size() == neighbor.notes.size()
                    && std::equal(event.notes.begin(), event.notes.end(), neighbor.notes.begin(),
                                  [](auto a,auto b){return a.pitch==b.pitch;})) {
                    for(size_t j=0;j<other.size();++j)
                        if(c.tpcs[j]!=other[j]) cost.melody+=repeatWeight;
                }
"""
with tempfile.TemporaryDirectory() as d:
    p=Path(d)
    (p/'spellingoptimizer.cpp').write_text('static double repeatWeight=0;\n'+src.replace(anchor,patch+anchor))
    (p/'repeats.cpp').write_bytes((root/'repeats.cpp').read_bytes())
    subprocess.run(['g++','-std=c++17','-O2','-I',root,'-I',root.parent/'moteur',p/'repeats.cpp','-o',p/'test'],check=True)
    subprocess.run([p/'test'],check=True)
