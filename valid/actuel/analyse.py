import csv
from collections import Counter
from pathlib import Path


def name(tpc):
    return "FCGDAEB"[(tpc - 13) % 7] + ["𝄫", "♭", "", "♯", "𝄪"][(tpc + 1) // 7]


def read_cases():
    for path in sorted(Path(".").glob("*.in.audit")):
        for line in path.read_text().splitlines():
            stage, bar, voice, key, old, new, separate, rank, *lists = line.split()
            source, target, first = [
                [int(v) for v in x.rstrip(",").split(",")] for x in lists
            ]
            changes = [(a, b) for a, b in zip(source, target) if a != b]
            yield (
                stage,
                path.name.split(".")[0],
                bar,
                voice,
                key,
                int(old),
                int(new),
                int(separate),
                int(rank),
                source,
                target,
                first,
                changes,
            )


if __name__ == "__main__":
    cases = list(read_cases())
    assert len(list(Path(".").glob("*.in.audit"))) == 220
    with open("Classic.csv", "w", encoding="utf-8-sig", newline="") as out:
        writer = csv.writer(out, delimiter=";", lineterminator="\n")
        writer.writerow(
            "Étape Fichier Mesure Voix Armure Avant Après Par_note Rang_accord Départ Cible Premier_choix_par_note Écarts".split()
        )
        for stage, f, b, v, k, o, n, s, r, x, y, z, changes in cases:
            if 1 < n < 10000:
                writer.writerow(
                    [
                        stage,
                        f,
                        b,
                        v,
                        k,
                        o,
                        n,
                        s,
                        r,
                        *[" ".join(map(name, a)) for a in (x, y, z)],
                        len(changes),
                    ]
                )
    for step in ("direct", "global"):
        rows = [r for r in cases if r[0] == step and r[6] < 10000]
        multi = [r for r in rows if r[6] > 1]
        print(step, len(rows), sum(r[6] for r in rows), Counter(r[6] for r in rows))
        print("Appuis supplémentaires", sum(r[6] - 1 for r in multi))
        print("Rang de la cible dans le cycle d’accord", Counter(r[8] for r in multi))
        for label, subset in [
            ("Note seule", [r for r in multi if len(r[9]) == 1]),
            (
                "Accord, un écart",
                [r for r in multi if len(r[9]) > 1 and len(r[12]) == 1],
            ),
            ("Accord, plusieurs écarts", [r for r in multi if len(r[12]) > 1]),
        ]:
            print(label, len(subset), sum(r[6] - 1 for r in subset))
            print(
                Counter(
                    (name(a), name(b)) for r in subset for a, b in r[12]
                ).most_common(6)
            )
            print(Counter(r[1] for r in subset).most_common(4))
