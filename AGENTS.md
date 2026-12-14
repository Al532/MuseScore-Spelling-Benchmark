# Continuer le banc

- Lire README.md, valid/Lire.txt et valid/moteur/versions.txt. Garder les références historiques dans references/ et les sorties locales dans valid/.
- Depuis la racine, exécuter python3 corpus.py puis bash valid/relancer.sh. Avant modification, comparer valid/Validation.csv à references/Validation.csv. Utiliser --voix avec corpus.py pour les aperçus multiparties.
- Modifier une hypothèse à la fois. Examiner valid/moteur/model.cpp, valid/validate.cpp et valid/stats.py. Distinguer les changements en saisie de ceux appliqués uniquement en global.
- Comparer séparément les 10 fichiers initiaux et les 210 de validation. Rapporter écarts par note, appuis J, événements hors cycle et régressions par compositeur. Le lot de validation a déjà été observé.
- Préserver la correction après accord complet et le contexte causal en direct. Ne jamais injecter les graphies de référence dans le calcul global.
- Garder les partitions et les rendus hors du dépôt public. Pour ajouter des éditions, documenter la provenance, les droits et les empreintes. Le lot multiparties est réservé aux aperçus tant que le moteur ne gère pas les parties indépendantes.
