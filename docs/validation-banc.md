# Validation sur banc GPT-9803

État de cette procédure : **à exécuter sur le matériel réel**. Le simulateur ne qualifie ni l’interface électrique, ni le firmware, ni les protections haute tension. La procédure est à intégrer aux règles de sécurité du banc et à exécuter par son opérateur habilité, avec une charge d’essai appropriée. Garder le STOP physique accessible.

Consigner : date UTC, opérateur, modèle, numéro de série, firmware exact, version de l’application, OS, pilote USB/adaptateur, port, interface UTILITY, débit, version du manuel **82PT-90000EH1** et fichiers journaux correspondants. Utiliser d’abord un programme connu sélectionné sur l’appareil, sans modifier ses paramètres depuis la console.

## 1. Identification et interfaces

Pour **USB direct**, puis **RS-232** :

1. Choisir la bonne interface dans UTILITY → INTER. En USB, utiliser 115200 ; en RS-232, faire correspondre le débit. Vérifier 8N1 sans flux.
2. Sélectionner le port, enregistrer le profil, puis Tester la connexion. Vérifier dans le journal qu’il n’y a qu’un TX `*IDN?\r\n` et les fragments RX associés.
3. Vérifier l’octet final **`0D 0A`** en vue hexadécimale. La validation RS-232 de cette terminaison est obligatoire ; conserver la preuve et le résultat exact d’identification.
4. Vérifier le bon modèle, numéro de série et firmware. Tester un port absent, un port ouvert par un terminal concurrent et un débit RS-232 incorrect : message lisible, aucun départ.
5. Alterner les profils : conserver deux ports et deux débits indépendants ; USB revient toujours à 115200. Vérifier `/dev/serial/by-id` sous Linux.
6. Vérifier l’état séparément. Aucun des contrôles précédents ne doit produire `FUNC:TEST ON`.

## 2. Parcours opérateur

1. Avec ID vide, liaison non identifiée, testeur occupé ou base non inscriptible, constater l’impossibilité de démarrer.
2. Scanner `0000123` avec le scanner HID puis saisir un autre ID au clavier. Entrée valide ; elle ne démarre jamais. Contrôler les zéros initiaux dans SQLite et JSON.
3. Sélectionner AUTO 003 sur le testeur, renseigner AUTO / 003 / étapes 1,2 dans l’application. Choisir volontairement un autre programme sur le testeur : aucun ON ne doit être envoyé.
4. Revenir au programme attendu, démarrer explicitement. Vérifier en base la présence du testId et de startedAt avant TX ON (journal + inspection SQLite pendant la phase de préparation si nécessaire).
5. Essayer un scan, une modification de port/profil/programme et une commande console pendant l’essai : tout reste verrouillé. Vérifier Arrêter sur chacun des quatre écrans.
6. Tester MANU, AUTO PASS, FAIL en première puis dernière étape, étape ignorée, étape très courte, résultat identique à l’essai précédent et essai arrêté. Aucun `TEST OFF` isolé ne doit créer PASS ; une provenance incertaine reste INCOMPLETE.
7. Refaire un essai sur le même objectId : deux UUID distincts. Vérifier que les résultats de l’essai précédent ne sont pas copiés comme confirmés.

## 3. Arrêt, HOLD et incertitude

1. Cliquer Arrêter pendant une lecture : OFF passe avant les lectures en attente. « Arrêt demandé » reste visible jusqu’au retour OFF ; l’arrêt est classé séparément du verdict.
2. Couper la liaison pendant l’essai : afficher l’état inconnu et l’instruction STOP physique ; conserver le verrouillage et les points déjà écrits. Actionner STOP physique, reconnecter le même port, vérifier l’identité puis OFF. Aucun ON de reprise automatique.
3. Reconnecter un autre numéro de série ou firmware : refuser la réconciliation. Revenir à l’appareil initial.
4. Interrompre le processus logiciel pendant l’essai, actionner STOP physique, relancer. L’essai reste interrompu, visible en historique et verrouille les nouveaux essais jusqu’à la confirmation de l’arrêt.
5. Sur un programme avec PASS HOLD ou FAIL HOLD, relever exactement `FUNC:TEST?`, `*SRE?` et MEAS. Le manuel ne promet pas `TEST HOLD` comme réponse. Si HOLD n’est visible qu’en façade, utiliser **HOLD en façade** pendant l’essai et **Continuer** explicitement. Vérifier qu’un ON correspond à une seule avance.
6. Si le firmware retourne OFF pendant HOLD sans autre indication exploitable, **ne pas qualifier le fonctionnement AUTO HOLD de cette version** : adapter d’abord le décodage à une preuve fiable et ajouter la trace aux tests. Ne pas assimiler ce OFF à une fin de séquence.
7. Simuler un délai d’écriture/de réponse avec un émulateur série : un ON ne doit jamais être renvoyé automatiquement ; observer une demande d’état. Une requête expirée ferme la session pour isoler les réponses tardives.

## 4. Catalogue et firmware

Pour chacune des **57 familles compatibles documentées** dans `data/commands.json`, créer une ligne de qualification avec : syntaxe, lecture/réglage, précondition de mode, paramètres, réponse réelle, erreur `SYST:ERR?`, firmware, numéro de série, interface, verdict et nom du journal. Qualifier séparément USB et RS-232, puis chaque firmware utilisé.

Commencer par les lectures : IDN, état, mode, numéro de programme, étapes AUTO, mesures, paramètres, erreurs, interlock. Ensuite seulement, sur des programmes d’essai dédiés, qualifier les réglages avec lecture de retour et `SYST:ERR?`. Rétablir la configuration de référence après chaque groupe.

Vérifier les bornes et dépendances : limites basse < haute, référence < haute, gamme de courant commune, contraintes puissance DCW, durée ACW à fort courant, mode MANU 000 pour TIMER OFF, noms et capacité AUTO 16 étapes. Les exemples du catalogue ne constituent pas des paramètres électriques recommandés.

Ne pas envoyer les 12 familles GB/SWEEP exclues. Examiner les ambiguïtés EH1 signalées dans le catalogue et demander confirmation constructeur avant d’étendre une plage nominale. Tester la réponse multilignes d’AUTO<n>:PAGE:SHOW et de MANU<n>:EDIT:SHOW ; conserver tous les fragments bruts. Vérifier `TEST:RET ON` et les événements asynchrones `OK`, puis rétablir OFF si souhaité. Le simulateur renvoie une erreur aux commandes qu’il n’émule pas ; il ne sert pas à qualifier ces réglages.

## 5. Mesures pendant l’exécution

1. Garder la case de qualification de tension décochée. Réaliser un essai suffisamment long en ACW, DCW puis IR. Comparer les réponses de MEAS et les points horodatés à la façade et à une référence de mesure appropriée.
2. Distinguer explicitement **consigne**, **valeur mesurée instantanée**, **valeur maximale retenue**, **valeur finale**. Vérifier notamment MAX HOLD, rampe, charge, unités et cadence. Faire varier la consigne/charge selon la procédure du banc pour établir la nature du champ tension.
3. Relever les statuts effectivement observés : TEST, RAMP, VIEW, PASS, FAIL, HOLD ou autres. La version présente ne trace en voltageV que TEST/RAMP qualifiés. Documenter les valeurs manquantes, `----`, dépassements de gamme et changements d’étape.
4. Pour AUTO, confirmer la disponibilité de `*SRE?` et sa signification. Une étape inconnue ne doit pas être inventée. Pour les étapes trop courtes, constater et documenter la limite de provenance.
5. Vérifier un point par seconde prévu, y compris un point null en cas de liaison occupée ou indisponible. Contrôler timestamp UTC, receivedAt, elapsedMs, step, voltageV, reportedVoltageV, qualité, courant/résistance et données brutes.
6. **Cocher la qualification uniquement après preuve que la tension reçue est réellement mesurée en cours d’essai.** Documenter cette preuve avec modèle/numéro de série/firmware/interface. Sinon laisser voltageV null et conserver la raison. Un changement de firmware/interface exige une nouvelle qualification.

## 6. Historique, affichage et cloud

- Vérifier la recherche de `0000123`, plusieurs essais du même objet, les détails d’étape, le verdict séparé du statut et l’export conforme à `export.schema.json`.
- La courbe doit afficher uniquement les tensions mesurées/qualifiées, avec des interruptions aux points null. Les valeurs finales restent dans le détail d’étape.
- Essayer 1024 × 600 sur l’écran réel, fenêtré puis plein écran : texte lisible, navigation au clavier, souris et doigt, défilement des réglages/diagnostics, aucun bouton d’arrêt masqué. Tester le clavier tactile du système si utilisé.
- Exécuter les essais de recette HTTPS de `cloud-api.md` seulement une fois le service fourni. Vérifier le fonctionnement local hors réseau.

Archiver le rapport signé de qualification et les journaux avec la version du logiciel et du firmware. Les résultats de simulation ne remplacent aucune case de cette procédure.
