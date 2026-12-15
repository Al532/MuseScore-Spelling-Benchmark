# MuseScore · Banc de test des enharmonies

Ce banc compare la graphie des notes proposées par MuseScore 4.7.8, le [fork MIDI Workflow](https://github.com/Al532/MuseScore-MIDI-Workflow/tree/74d3e22e6f08cb33e9506b9263e04dbf23bc48ff) et deux variantes expérimentales. Il rejoue les attaques du MusicXML avec des extraits de moteur C++ autonomes. La simulation ne nécessite ni Qt ni installation de MuseScore.

## Fork actuel · cycle J contextuel

Le [moteur faa7182](https://github.com/Al532/MuseScore-MIDI-Workflow/tree/faa71829dc6ef3ace8174adf26f5bfc13a79c05c) est mesuré séparément des quatre catégories historiques. Sur les **220 partitions piano** (574 552 attaques), voici les appuis simulés pour retrouver les graphies du MusicXML. Les deux colonnes utilisent les mêmes notes de départ. Seul le classement des alternatives de note individuelle change.

| Preset | Étape | Écarts par note | J avant | J après | Gain |
| --- | --- | ---: | ---: | ---: | ---: |
| Classic | Saisie | 15 292 | 14 034 | 13 116 | 6,54 % |
| Classic | Après Optimize | 20 211 | 17 938 | 16 842 | 6,11 % |
| Modern | Saisie | 17 324 | 16 379 | 14 954 | 8,70 % |
| Modern | Après Optimize | 28 282 | 25 520 | 23 354 | 8,49 % |

[Protocole et analyse des corrections en plusieurs appuis](valid/actuel/README.md) · [Bilan par lot et compositeur](references/faa7182/Bilan-J.csv) · [Résultats par partition](references/faa7182/Appuis-J.csv) · [Détail Classic](references/faa7182/Classic.csv)

La commande `bash valid/relancer.sh` exécute aussi cette catégorie. Pour la lancer seule, utiliser `bash valid/actuel/run.sh` après vérification du corpus.

## Reproduire les mesures

Sous Linux, avec Python 3.10 ou supérieur, pip, curl, Bash et g++ compatible C++17, depuis la racine du dépôt :

```bash
python3 corpus.py --voix
bash valid/relancer.sh
cmp valid/Validation.csv references/Validation.csv
```

Utiliser `python3 corpus.py` pour le piano seul. Les 674 partitions sont incluses dans ce dépôt privé. Le script contrôle leurs empreintes SHA-256 et télécharge uniquement les fichiers manquants depuis leurs sources. En cas de divergence, le programme s'arrête pour permettre une vérification de l'édition. Pour un contrôle sans accès réseau, lancer `python3 corpus.py --check --voix`.

| Lot | Fichiers | Attaques | Fonction |
| --- | ---: | ---: | --- |
| Piano initial | 10 | 21 631 | Mise au point et contrôle |
| Piano complémentaire | 210 | 552 921 | Validation séparée |
| Bach et Monteverdi | 454 | 151 591 | Aperçus, moteur multiparties à développer |

Une partition peut correspondre à un mouvement. Les 220 fichiers piano proviennent du [corpus ASAP](https://github.com/CPJKU/asap-dataset), sous CC BY-NC-SA 4.0. Voir [sources et limites](large/Piano/Source-ASAP.md) et [inventaire](large/Piano/Inventaire.csv). Le lot multiparties utilise la distribution music21 10.5.2 et les entrées retenues de [Voix.csv](large/Voix.csv). Les conditions varient selon les éditions, consulter [la notice](large/Licence-music21.txt). Les partitions figurent dans `large/Piano/MusicXML/` et `large/Voix/`. Garder le dépôt privé tant que son historique contient les partitions. Les PDF de gravure restent locaux.

## Protocole

- En saisie MIDI, le moteur réévalue l'accord pendant la saisie. Seule l'attaque complète est notée. Le contexte est corrigé avant l'attaque suivante.
- En mode global, la saisie brute sans correction est suivie d'Optimize. Les variantes Identique et Fixe isolent l'effet de l'optimisation en conservant la même entrée.
- Un écart correspond à une attaque dont la graphie diffère du XML, y compris si plusieurs écritures sont défendables. Les prolongations de liaisons ne sont pas recomptées. La colonne J estime les appuis de correction par note ou par accord. Deux événements hors cycle sont comptabilisés séparément.
- Centre utilise la distance au centre local sur la ligne des quintes, inspirée de [Chew et Chen](https://ismir2003.ismir.net/papers/Chew.pdf). Vote utilise les fréquences locales comme votes de toniques possibles, inspiré de [Meredith](https://www.titanmusic.com/papers/public/meredith-ps13-jnmr.pdf). Ces adaptations utilisent jusqu'à 16 événements par côté en global et le passé disponible en direct. Voir [les variantes](valid/Lire.txt).

## Référence sur les 210 partitions

| Moteur | Écarts MIDI | Appuis J | Écarts après Optimize | Appuis J |
| --- | ---: | ---: | ---: | ---: |
| Standard | 29 897 | 36 991 | 28 099 | 38 607 |
| Fork | 17 727 | 16 370 | 24 420 | 20 054 |
| Centre | 17 248 | 16 034 | 21 193 | 18 101 |
| Vote | 16 945 | 15 674 | 20 355 | 17 314 |

[Résultats par partition](references/Validation.csv) · [Totaux et contrôles](references/bilan) · [Expériences initiales](references/Resultats.csv)

Le moteur est un instantané. Le banc ne suit pas automatiquement les modifications du fork. Les fichiers C++ dérivés de MuseScore sont sous GPL v3, voir [COPYING](COPYING) et [les versions](valid/moteur/versions.txt).

## Aperçus locaux

Sous Linux avec librsvg-2 et les bibliothèques Cairo, après téléchargement des deux lots, dans un environnement Python dédié :

```bash
python3 -m pip install verovio==6.4.1 pymupdf cairocffi
python3 apercus/rendu.py
python3 apercus/catalogue.py
```

Les PDF Apercu, Piano et Polyphonie présentent les premières mesures regravées. Des indications de tempo ou liaisons en fin d'extrait peuvent manquer. Le cache clean/ est à renouveler si les sources changent.
