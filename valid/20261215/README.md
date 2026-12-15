# Répétitions MIDI · 15 décembre 2026

Moteur et en-tête du [fork au commit 6e8fddf](https://github.com/Al532/MuseScore-MIDI-Workflow/tree/6e8fddf63cc37d3c504b49a066b2276d696fdf02/src/engraving/dom). Adaptateur piano de valid/moteur. Entrée autonome, hors du bilan historique.

Lancer `python3 valid/20261215/run.py` depuis la racine. Le script instrumente une copie temporaire. Colonnes CSV sans en-tête : mode, poids, si dièses conservés sur G#7, essais G#7, accords intégralement conservés, essais.

On injecte l'accord corrigé dans le contexte, puis on ressaisit les mêmes hauteurs de bas en haut. Armures −3, 0, +3. Historique de 1, 4 ou 8 attaques complété en amont par des accords de do majeur. La provenance manuelle est simulée, pas détectée. Le coût augmente de 0 à 4 par pas de 0,1 pour chaque note réorthographiée à hauteurs identiques dans le même ordre et à armure inchangée. avoidRare actif.

| Mode | À poids nul | Premier poids sans erreur |
|---|---:|---:|
| 0 · graphies rares simples, doubles interdites | 7/54 | 2,1 |
| 1 · doubles interdites strictement | 0/36 | aucun |
| 2 · doubles libres | 6/36 | 2,2 |
| 3 · seule la graphie précédente est réadmise en plus des choix ordinaires | 6/36 | 2,2 |

Pour sol♯7 seul, 9/9 si♯ conservés dès 1,9. Pour les modes 1 à 3, mêmes 36 cas, ne pas sommer. Le mode 3 teste une exception sur l'accord complet. Les préfixes gardent le filtre. Aucun test de changement de fonction, de silence, de renversement, d'import ou de contexte éloigné. Ce seuil est propre au lot synthétique. Aucun changement du moteur de production.
