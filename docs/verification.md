# Vérifications de réalisation — 14 décembre 2026

Environnement : Windows 11 x64, Qt 6.11.2, MinGW/GCC 13.1, CMake/Ninja. Rendu QML logiciel pour les tests automatisés.

| Vérification | Résultat |
|---|---|
| Configuration CMake et compilation Release du logiciel, du cœur et des tests | Exécutées avec succès |
| 24 cas de test du cœur | Passés (26 lignes PASS avec initialisation/nettoyage QtTest) |
| Scénario UI QML / clavier / clic / navigation / arrêt visible | Passé (3 lignes PASS avec initialisation/nettoyage) |
| Captures des quatre écrans en 1024 × 600 | Produites et inspectées |
| Bascule plein écran dans le test Qt | Exécutée ; ne qualifie pas un écran tactile physique |
| Paquet Windows sans Qt dans PATH et sans chemins QML de développement | Auto-contrôle réussi : QML chargé sans avertissement, SQLite inscriptible, taille 1024 × 600, aucun port ouvert, zéro démarrage, sortie 0 |
| Catalogue | 69 familles présentes, dont 57 GPT-9803 et 12 explicitement exclues |
| Port physique / testeur réel | Non exécuté |
| Compilation / exécution Linux, MSVC | Non exécutées dans cet environnement |
| Serveur HTTPS de recette | Non fourni, intégration réseau à tester |

Les cas du cœur couvrent : identification et modèle inattendu ; unités ACW/IR et champs indisponibles ; ID avec zéros ; réponses fragmentées ; octets TX/RX et CR LF ; expiration d’une requête ; priorité OFF ; test de connexion limité à IDN ; MANU PASS ; AUTO PASS/FAIL ; arrêt/verrouillages ; résultats hérités et incomplets ; HOLD/continuation explicite ; coupure/reconnexion ; reprise après redémarrage ; SQLite/export ; profils distincts ; commandes console refusées ; couverture du catalogue ; délai d’écriture ON sans répétition ; même objectId et UUID distincts ; base indisponible sans démarrage ; rejet des contrats/URL HTTPS invalides.

Le test UI a détecté puis permis de corriger un effacement du champ ID lié à une réévaluation QML pendant la frappe. Il saisit réellement les touches `0000123` puis Entrée, vérifie l’absence de départ automatique et clique le bouton Démarrer. L’inspection de l’historique a aussi permis de corriger le traitement d’un filtre vide lié aux chaînes nulles SQL ; ce cas est maintenant vérifié dans les deux suites. La courbe est inspectée avec un point acquis par le simulateur. Les tests vérifient également que les points non qualifiés gardent voltageV null.

Reproduction :

```powershell
.\scripts\build-windows.ps1
```

Rapports détaillés et captures de développement : `.work/core-test.txt`, `.work/ui-test.txt`, `.work/screenshots/page-0.png` à `page-3.png`. Les journaux CTest sont sous `build/Testing/Temporary` après exécution CTest. Le dossier `.work` n’est pas inclus dans le paquet de l’application.

Restent à réaliser les validations de `validation-banc.md` : terminaison RS-232, pilotes, commandes et réponses par firmware, état HOLD réel, vitesse/étapes brèves, provenance des résultats, nature mesurée du champ tension, arrêt physique et protections du banc, scanner HID et tactile réels. Les préconditions conservatrices du logiciel peuvent produire INCOMPLETE pour un essai légitime lorsque le protocole ne fournit pas assez de preuves ; cette limite est documentée dans le README.
