"""Deux essais indépendants sur les entrées de run.sh, sans toucher au moteur de référence."""

from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parent
inputs = sorted(root.glob("*.in"))
assert len(inputs) == 220
source = (root / "spellingoptimizer.cpp").read_text()
variants = {
    "Fa": (
        "cost.melody = keyCost * settings.keyWeight + penalty;",
        "cost.melody = (singleCycle ? std::min(keyCost, 1) : keyCost) * settings.keyWeight + penalty;",
    ),
    "Octaves": (
        "manual && event.notes.size() == 1;",
        "manual && count == 1 && std::all_of(current.begin(), current.end(), "
        "[&](int t) { return t == current.front(); });",
    ),
}

with tempfile.TemporaryDirectory() as tmp:
    folder = Path(tmp)
    for label, (old, new) in variants.items():
        assert source.count(old) == 1
        engine = folder / "engine.cpp"
        engine.write_text(source.replace(old, new))
        exe = folder / "compare"
        subprocess.run(
            [
                "g++",
                "-std=c++17",
                "-O3",
                "-iquote",
                root,
                "-iquote",
                root.parent / "moteur",
                root / "compare.cpp",
                engine,
                "-o",
                exe,
            ],
            check=True,
        )

        def run(path):
            if not (folder / path.name).exists():
                (folder / path.name).symlink_to(path)
            subprocess.run(
                [exe, path.name], cwd=folder, stdout=subprocess.DEVNULL, check=True
            )

        with ThreadPoolExecutor(2) as pool:
            list(pool.map(run, inputs))
        for stage in ["direct", "global"]:
            gains = losses = 0
            for path in inputs:

                def read(directory):
                    return [
                        line.split()
                        for line in (directory / (path.name + ".audit"))
                        .read_text()
                        .splitlines()
                        if line.startswith(stage)
                    ]

                for a, b in zip(read(root), read(folder), strict=True):
                    assert a[:4] == b[:4] and a[8:10] == b[8:10]
                    assert (int(a[5]) >= 10000) == (int(b[5]) >= 10000)
                    delta = int(a[5]) - int(b[5])
                    gains += max(0, delta)
                    losses += max(0, -delta)
            print(
                label,
                stage,
                "gains",
                gains,
                "pertes",
                losses,
                "solde",
                gains - losses,
                flush=True,
            )
