# Fork actuel · faa7182

Les fichiers spellingoptimizer.cpp et spellingoptimizer.h sont ceux du [fork faa7182](https://github.com/Al532/MuseScore-MIDI-Workflow/tree/faa71829dc6ef3ace8174adf26f5bfc13a79c05c/src/engraving/dom). Le banc réutilise l’adaptateur piano et le cycle historique de note seule de [b8b029f](https://github.com/Al532/MuseScore-MIDI-Workflow/blob/b8b029fa45eb6e61c9f9853428ecd42aa70f2def/src/engraving/dom/score.cpp#L996-L1038), identique à moteur/cycle.inc. Les deux classements sont appliqués aux mêmes écarts. La saisie automatique et Optimize ne changent donc pas entre les deux colonnes.

## Reproduction depuis la racine

```bash
python3 corpus.py --check
bash valid/actuel/run.sh
for f in Bilan-J Appuis-J Classic; do
    cmp "valid/actuel/$f.csv" "references/faa7182/$f.csv" || exit 1
done
python3 valid/actuel/essais.py
```

La dernière commande est facultative. Elle compile deux variantes temporaires indépendantes et compare leurs coûts en Classic.

## Mesure

- En direct, la simulation corrige chaque attaque achevée avant la suivante. L’historique comprend la mesure en cours et la précédente dans la voix. Lorsque des notes sont tenues, le banc évalue séparément les nouvelles attaques.
- En global, optimizeGlobal reçoit la saisie brute sans correction. Les reprises séparent les sections et les silences relancent les fenêtres PS13. Les corrections sont ensuite simulées de gauche à droite avec le passé corrigé et, si disponible, la prochaine attaque optimisée hors silence ou reprise.
- Pour chaque événement, le banc retient le minimum entre les corrections individuelles et les trois premières propositions d’accord, avec le repli historique si nécessaire. Il ne cherche pas de combinaison entre une transformation de l’accord et des retouches individuelles. Les deux événements hors cycle sont exclus des totaux d’appuis dans les quatre scénarios.
- Une graphie différente du XML peut se défendre musicalement. Le banc compte les appuis sur J, sans les gestes de sélection, les déplacements ou les annulations. Les deux scénarios de correction sont indépendants.
- Dans [Classic.csv](../../references/faa7182/Classic.csv), les mesures sont numérotées à partir de 1 selon l’ordre XML. Le rang 0 signifie que la cible n’est pas proposée en bloc ou que la correction est individuelle. La première proposition par note ne liste que les notes à changer, dans l’ordre des hauteurs. Les lettres suivent la notation internationale.

## Où reste-t-il plusieurs appuis en Classic ?

| Événements accessibles | Saisie | Après Optimize |
| --- | ---: | ---: |
| 1 appui | 12 356 | 15 763 |
| 2 appuis | 338 | 471 |
| 3 appuis | 16 | 31 |
| 4 appuis | 9 | 11 |
| Total à plus d’un appui | 363 | 513 |
| Appuis au-delà du premier | 397 | 566 |

En saisie, 75 cas concernent une attaque individuelle, 8 un accord dont une seule note diffère et 280 un accord dont plusieurs notes diffèrent. Ces 280 accords représentent 314 des 397 appuis supplémentaires. Après Optimize, les effectifs sont respectivement de 66, 7 et 440, avec 493 des 566 appuis supplémentaires dans le dernier groupe.

**Les octaves constituent une première piste.** En saisie, 78 événements difficiles sont des redoublements à graphie uniforme au départ et à l’arrivée. On trouve notamment 48 sol vers fa𝄪 et 22 ré vers do𝄪. Le cycle d’accord ordinaire écarte les doubles. Une correction par note peut donc répéter le même geste à chaque octave.

**La table d’armure domine parfois la lecture.** Avec six dièses, 28 corrections individuelles passent de mi♯ à sol𝄫 avant fa♮ en saisie. Dans la sonate nº 24 de Beethoven, deuxième mouvement, la mesure XML 76 en donne un exemple. La table donne à fa♮ un coût de 100, multiplié par 4, au lieu du coût ordinaire de 1 pour une note hors armure. Sur les 75 cas individuels, 44 autres ont une double altération pour cible. Une préférence générale pour les graphies simples serait donc risquée.

**Les répétitions concentrent une partie des résultats.** Après Optimize, 84 événements de l’Alborada del gracioso de Ravel demandent de remplacer les deux fa par des mi♯ dans fa–sol–fa–sol. On ne trouve que deux occurrences difficiles de ce type dans la même pièce en saisie. Ces cas justifient d’étudier les redoublements au sein d’accords mixtes séparément des octaves pures.

## Essais indépendants en Classic

| Changement simulé uniquement dans le cycle manuel | Saisie, gagnés / perdus | Après Optimize, gagnés / perdus |
| --- | ---: | ---: |
| Plafonner le coût d’armure à 1 pour la note seule | 28 / 0 | 20 / 0 |
| Appliquer le classement individuel aux octaves de graphie uniforme | 83 / 1 | 101 / 0 |

Les octaves offrent le gain net le plus important des deux essais. Le plafonnement traite un cas plus circonscrit sans régression observée. Ces résultats portent sur le même corpus déjà examiné. Les deux variantes n’ont pas été testées ensemble et ne font pas partie du moteur de référence.
