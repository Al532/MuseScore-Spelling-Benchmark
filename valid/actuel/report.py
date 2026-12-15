import csv, collections
from pathlib import Path

groups = collections.defaultdict(list)
with open("Appuis-J.csv", "w", encoding="utf-8-sig") as file:
    w = csv.writer(file, delimiter=";", lineterminator="\n")
    w.writerow(
        "Lot Compositeur Titre Fichier Preset Étape Attaques Écarts J_avant J_après Économie_nette Gains Pertes Hors_cycle Événements_améliorés Événements_dégradés".split()
    )
    for f, c, t, n, lot, *_ in list(
        csv.reader(
            open("../../large/Piano/Inventaire.csv", encoding="utf-8-sig"),
            delimiter=";",
        )
    )[1:]:
        lines = Path(f).with_suffix(".res").read_text().splitlines()
        assert len(lines) == 4
        for line in lines:
            pr, step, *x = line.split()
            count, a, b, old, miss, new, gain, loss, better, worse = map(int, x)
            assert count == int(n) and old - new == gain - loss
            p = ["Classic", "Modern"][int(pr)]
            vals = [count, a + b, old, new, old - new, gain, loss, miss, better, worse]
            w.writerow([lot, c, t, f, p, step, *vals])
            for group in ("Total", lot, c):
                groups[group, p, step].append(vals)
with open("Bilan-J.csv", "w", encoding="utf-8-sig") as file:
    w = csv.writer(file, delimiter=";", lineterminator="\n")
    w.writerow(
        "Groupe Preset Étape Fichiers Attaques Écarts J_avant J_après Économie_nette Gains Pertes Hors_cycle Événements_améliorés Événements_dégradés Fichiers_améliorés Fichiers_dégradés".split()
    )
    for (g, p, s), rows in sorted(groups.items()):
        v = list(map(sum, zip(*rows)))
        r = [
            g,
            p,
            s,
            len(rows),
            *v,
            sum(x[4] > 0 for x in rows),
            sum(x[4] < 0 for x in rows),
        ]
        w.writerow(r)
        if g in ("Total", "initial", "nouveau") or v[4] < 0:
            print(*r, round(100 * v[4] / v[2], 2) if v[2] else "")
