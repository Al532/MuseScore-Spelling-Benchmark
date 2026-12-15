from bisect import bisect_right
from multiprocessing import Pool

# Même lecteur XML que inputs.py. Séparer silences et reprises pour optimizeGlobal.
exec(open("../arm.py").read().split("from bisect")[0])


def prepare(path):
    cuts.clear()
    events = defaultdict(list)
    for note in read_score(path):
        events[note.bar, note.pos, note.voice, note.order].append(note)
    with open(path.stem + ".in", "w") as stream:
        print(len(events), file=stream)
        for (bar, pos, voice, order), notes in events.items():
            rest = bisect_right(cuts[voice], (bar, pos))
            section = bisect_right(cuts[0], (bar, pos))
            print(
                bar, voice, order, rest, section, notes[0].key, len(notes), file=stream
            )
            for n in notes:
                print(n.midi, n.ref, n.chain, int(n.tied), file=stream)


if __name__ == "__main__":
    with Pool(2) as pool:
        pool.map(
            prepare,
            sorted(Path("../../large/Piano/MusicXML").glob("*.musicxml")),
            chunksize=1,
        )
