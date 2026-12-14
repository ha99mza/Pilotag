# Pilotage GPT-9803

Application de bureau en **C++17, Qt 6, Qt Quick/QML et CMake**, en français, pour le GW Instek GPT-9803. Quatre écrans : Test, Historique, Réglages, Commandes et diagnostic. Taille minimale 1024 × 600 ; F11 bascule le plein écran. Les boutons d’action ont une hauteur de 44 pixels et l’arrêt reste accessible sur chaque écran.

## Lancement immédiat sous Windows

Le dossier `dist/PilotageGPT` contient la compilation Windows et ses dépendances Qt après exécution du script de packaging.

- Double-cliquer sur **`Lancer-simulateur.cmd`** pour essayer sans appareil.
- Double-cliquer sur **`Lancer-testeur.cmd`** pour utiliser un port physique.
- Ou lancer `dist\PilotageGPT\pilotage.exe --simulate --fullscreen`.

Aucun lancement de l’application, branchement, reconnexion ou scan ne déclenche d’essai. Le simulateur utilise un dossier de données séparé par défaut.

Pour un contrôle de déploiement sans appareil : `pilotage.exe --self-check --data-dir CHEMIN_TEMPORAIRE` charge l’interface et SQLite, écrit `self-check.json` puis quitte avec un code de succès/échec. Aucun port n’est ouvert.

### Premier essai simulé

1. Ouvrir **Réglages**, garder le scénario `PASS`, puis **Connecter**. L’identification affiche `GPT-9803 / SIM000000001 / SIM-1.0`.
2. Revenir à **Test**, cliquer **Vérifier l’état** : `TEST OFF` rend l’appareil disponible.
3. Saisir ou scanner `0000123`, puis **Entrée** ou **Valider**. L’ID reste une chaîne et conserve ses zéros.
4. Cliquer séparément **Démarrer**. Le programme attendu par défaut est **AUTO 003, étapes 1 et 2**.
5. Après quelques secondes, consulter le verdict et l’historique. Sélectionner l’essai puis **Exporter JSON**.

Les scénarios `FAIL`, `HOLD`, `INCOMPLETE`, `STALE` et `LINK_LOSS` se sélectionnent dans Réglages. `HOLD` attend **Continuer**. Avec `LINK_LOSS`, utiliser le bouton **STOP simulé** qui apparaît, puis **Reconnecter le même port** dans Réglages et **Vérifier l’état**. Ce bouton reproduit l’action physique de STOP uniquement dans le simulateur. Le simulateur en mémoire ne représente pas une persistance matérielle indépendante du processus.

## Compiler

Prérequis : **Qt ≥ 6.5**, modules Core, Gui, Quick, QuickControls2, SerialPort, Sql (pilote SQLite), Network et Test ; CMake ≥ 3.21 ; Ninja ; compilateur C++17 compatible avec le kit Qt. Aucun service cloud, Python ou connexion réseau n’est requis à l’exécution. Python sert seulement à régénérer le catalogue.

### Windows / MinGW

Installer un kit Qt Desktop MinGW et **Qt Serial Port** avec le Qt Maintenance Tool. Utiliser le MinGW livré pour ce kit, pas un compilateur provenant d’une autre installation.

Depuis PowerShell dans le projet :

```powershell
powershell -ExecutionPolicy Bypass -File scripts/build-windows.ps1 -Package
```

Les chemins par défaut correspondent à l’environnement de développement utilisé : Qt `C:\Qt\6.11.2\mingw_64`, MinGW `C:\Qt\Tools\mingw1310_64\bin`. Pour un autre kit :

```powershell
.\scripts\build-windows.ps1 -QtRoot C:\Qt\6.x.y\mingw_64 -MingwBin C:\Qt\Tools\mingwXXXX_64\bin -Package
```

Compilation manuelle, avec le compilateur et le dossier `bin` de Qt dans `PATH` :

```powershell
cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH=C:/Qt/6.11.2/mingw_64 -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
.\build\pilotage.exe --simulate
```

MSVC est également utilisable avec un **kit Qt MSVC correspondant**, depuis son environnement développeur ; utiliser alors un autre dossier de build. Ce kit n’a pas été testé ici.

Le packaging appelle `windeployqt --qmldir qml` pour inclure les imports QML, plugins et DLL. Voir la [documentation officielle de déploiement Qt Windows](https://doc.qt.io/qt-6/windows-deployment.html). Ne pas copier uniquement l’exécutable. Les licences des dépendances Qt installées sont copiées dans le dossier de distribution.

### Linux

Installer un kit Qt Desktop ≥ 6.5 avec Qt Serial Port, ou les paquets de développement Qt de la distribution si leur version satisfait cette exigence. Avec les paquets Debian/Ubuntu, les noms habituels sont `qt6-base-dev`, `qt6-declarative-dev`, `qt6-serialport-dev`, `libqt6sql6-sqlite` ; les modules QML Controls, Layouts, Dialogs, Window et Templates doivent aussi être disponibles. Une version Qt système plus ancienne exige un kit Qt récent séparé.

```bash
# Le préfixe doit être celui de votre kit Qt Linux.
bash scripts/build-linux.sh -DCMAKE_PREFIX_PATH="$QT_ROOT_DIR"
./build-linux/pilotage --simulate
./build-linux/pilotage --fullscreen
```

Équivalent sans script :

```bash
cmake -S . -B build-linux -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$QT_ROOT_DIR"
cmake --build build-linux --parallel
QT_QUICK_BACKEND=software ctest --test-dir build-linux --output-on-failure
```

Le pilote de plateforme Qt (`xcb`, Wayland ou celui de la cible embarquée), une police lisible comme Noto Sans et leurs bibliothèques système doivent être installés. `QT_QUICK_BACKEND=software` permet un rendu logiciel lorsque nécessaire. Les détails d’empaquetage dépendent de la distribution : [déploiement Qt Linux](https://doc.qt.io/qt-6/linux-deployment.html).

## Liaison physique

Dans Réglages → Testeur, choisir **USB** ou **RS-232**, sélectionner un port ou saisir son chemin, puis enregistrer/connecter. Les profils ont des ports et débits indépendants dans `QSettings`.

| Interface du testeur | Réglage |
|---|---|
| USB direct, port série virtuel | 115200 bauds fixe |
| RS-232, y compris via adaptateur USB–RS-232 | 9600, 19200, 38400, 57600 ou 115200, identique à celui du testeur |
| Les deux | 8 bits, aucune parité, 1 stop, aucun contrôle de flux |

Sélectionner aussi l’interface sur le testeur dans **UTILITY → INTER**. Sous Windows, utiliser par exemple `COM6` et installer le pilote USB du constructeur si nécessaire. Sous Linux, utiliser `/dev/ttyACM0`, `/dev/ttyUSB0`, `/dev/ttyS0` ou un lien `/dev/serial/by-id/...` existant. Accorder à l’utilisateur l’accès au groupe propriétaire du port (souvent `dialout`), puis rouvrir la session ; ne pas exécuter l’application en root. Un port ouvert par un terminal ou une autre instance ne peut pas être partagé.

**Tester la connexion** n’envoie que `*IDN?`. Après identification, **Vérifier l’état** est une action séparée. Pendant un essai, même incertain, le profil, le port, le programme et l’ID sont verrouillés. Seule une reconnexion au même port enregistré est possible ; le modèle, numéro de série **et firmware** doivent correspondre.

## Référence du protocole

Source primaire : [GW Instek, GPT-9000 / GPT-9000A Series User Manual, référence **82PT-90000EH1**, révision **EH1**](https://www.gwinstek.com/en-US/products/downloadSeriesDownNew/10505/793), 187 pages, chapitre Remote Control pp. 116–165. Le GPT-9803 figure parmi les modèles couverts. La [fiche officielle GPT-9800](https://www.gwinstek.com/en-US/products/detail/GPT-9800) confirme ACW, DCW et IR sur le 9803 ; **GB est exclu**.

`data/commands.json` contient **69 familles** : 57 documentées pour le GPT-9803 et 12 explicitement exclues (GB / SWEEP d’autres modèles). Chaque entrée expose syntaxe courte, lecture/réglage, paramètres/plages, modes, réponse, page source et réserves. Les formes courtes sont celles des majuscules du manuel. `python tools/build_catalog.py` régénère le fichier. L’écran affiche le firmware identifié ; aucune version réelle n’est présentée comme qualifiée sans validation de banc. Le constructeur ne fournit pas dans ce manuel une matrice exhaustive commande × version de firmware.

Les commandes de base, `MAIN:FUNC?`, `MANU:STEP?` / `AUTO:STEP?` et `*SRE?` sont utilisées par le contrôleur. Dans ce protocole, `*SRE?` lit l’étape AUTO courante ; il ne faut pas lui attribuer la sémantique générique IEEE d’un autre appareil. Les ambiguïtés du manuel (par exemple DCW 6.100 kV en programmation contre 6.000 kV nominal, exemple ARC incohérent) sont visibles dans le catalogue.

TX utilise exclusivement **ASCII + CR LF (`0D 0A`)**, y compris depuis la console. Cette terminaison USB est celle indiquée validée dans votre cahier des charges ; **elle n’a pas été vérifiée ici sur du matériel**. Le contrôle RS-232 reste à effectuer. Le journal horodaté UTC conserve les fragments RX et les octets TX signalés écrits par le pilote Qt, ainsi que les commandes automatiques, erreurs et délais. Cela atteste la remise des octets au pilote, pas leur réception électrique par l’instrument. La vue mémoire garde les 2 000 dernières entrées, le fichier journal conserve la session complète.

## Exécution et provenance des résultats

- Un UUID `testId` identifie chaque exécution ; `objectId` peut être réutilisé. Après un essai, valider à nouveau l’ID avant de redémarrer.
- L’intention de départ est durablement enregistrée **avant** toute commande `FUNC:TEST ON`. Le mode et le numéro de programme sur l’appareil sont vérifiés ; l’application ne sélectionne pas silencieusement un programme différent.
- Une seule requête avec réponse est en vol. Les fragments sont assemblés, les réponses multilignes documentées sont prises en charge. Les délais sont bornés. Après expiration d’une requête, le port est fermé pour éviter d’attribuer une réponse tardive à la requête suivante.
- Les réglages n’ont pas d’ACK documenté : le contrôleur attend la notification d’écriture, puis interroge l’état. Un délai d’écriture de démarrage ne provoque **jamais** un renvoi de ON. OFF est prioritaire sur les lectures en attente, mais une requête en vol conserve sa limite de temps.
- `TEST OFF` ne vaut jamais PASS. Le verdict provient exclusivement des réponses MEAS et de la preuve de leur appartenance à l’exécution.
- Avant ON, une référence MEAS est lue pour chaque étape. Pour confirmer un résultat final, l’étape doit avoir été observée active dans la session courante (*SRE? pour AUTO, mesure TEST/RAMP pour MANU), sans rupture, et sa réponse terminale doit différer de cette référence. Les étapes observées terminées avant une interruption restent conservées.
- **Limite volontaire : une réponse finale identique à la précédente reste INCOMPLETE**, même si elle pourrait être légitime. Le protocole ne fournit pas d’identifiant d’exécution. Un essai trop court pour observer son étape peut aussi rester incomplet. Aucun mécanisme implicite ne transforme ces cas en PASS. Le second essai simulé identique illustre cette règle.
- PASS exige toutes les étapes attendues confirmées PASS ; une étape confirmée FAIL donne FAIL ; le statut d’exécution reste séparé (`COMPLETED`, `INTERRUPTED`, `INCOMPLETE`, etc.). Arrêt demandé reste visible jusqu’à confirmation OFF. Une rupture de liaison ou un redémarrage impose une réconciliation et interdit tout nouveau départ.
- Le manuel documente l’avance depuis HOLD avec ON, mais pas une réponse HOLD standard à `FUNC:TEST?`. L’application reconnaît HOLD s’il est reçu. Sinon, **HOLD en façade** permet à l’opérateur de confirmer l’affichage réel, puis **Continuer** envoie explicitement ON. Le comportement exact de HOLD sur votre firmware doit être vérifié avant usage AUTO avec HOLD.

La console utilise le même moteur. Elle est entièrement réservée au contrôleur pendant l’essai ; les démarrages/arrêts manuels sont réservés aux boutons tracés même hors essai. Les commandes GB/SWEEP sont exclues. Les autres commandes libres sont envoyées telles quelles, sans interpréter les plages : respecter les indications du catalogue et vérifier `SYST:ERR?` après un réglage.

## Mesures et données

SQLite est créée dans `QStandardPaths::AppLocalDataLocation` : normalement `%LOCALAPPDATA%\Pilotage\PilotageGPT` sous Windows et `~/.local/share/Pilotage/PilotageGPT` sous Linux. `--simulate` ajoute `/simulation`. `--data-dir CHEMIN` permet un emplacement explicite. Un verrou empêche deux instances d’écrire dans le même dossier. Ne pas partager le même instrument entre plusieurs applications ou plusieurs dossiers d’instances.

Chaque point est planifié à 1 Hz, horodaté UTC, avec temps monotone écoulé. Un point null est écrit immédiatement puis complété si une réponse exploitable arrive ; une requête occupée ou une coupure laisse le point null avec sa raison. `reportedVoltageV` conserve ce que rapporte le testeur ; **`voltageV` ne reçoit cette valeur que pour une réponse TEST/RAMP et après qualification opérateur** de son caractère mesuré. La qualification est liée au numéro de série, au firmware et à l’interface. Les consignes, valeurs VIEW et finales ne sont pas tracées comme mesures en cours. Les valeurs simulées portent la qualité `simulated`. Courant et résistance sont conservés si disponibles.

La base emploie WAL et `synchronous=FULL`. Les points déjà écrits survivent à un arrêt du logiciel. Au redémarrage, les essais non réconciliés sont classés interrompus, avec fin inconnue (`finishedAt: null`) jusqu’à confirmation de l’arrêt. Sauvegarder une base active avec un outil SQLite adapté, ou après fermeture de l’application ; ne pas copier seulement le fichier principal en omettant un WAL actif.

Export JSON version 1 : [schéma](docs/export.schema.json), [contrat HTTPS](docs/cloud-api.md). La synchronisation reste désactivée tant que l’URL HTTPS et le contrat ne sont pas configurés. File d’attente durable issue de SQLite, reprise après coupure, clé `Idempotency-Key: testId`, vérification TLS et accusé contenant le même testId. L’échec cloud ne bloque ni le stockage local ni les essais. Un contrat différent nécessite un adaptateur dans `CloudSync`.

## Livrables et validation

- [Architecture](docs/architecture.md)
- [Procédure de validation sur banc](docs/validation-banc.md)
- [Vérifications exécutées et limites](docs/verification.md)
- `tests/core_tests.cpp` : identification, fragmentation, délais, non-répétition de ON, priorité OFF, modes/verdicts, HOLD, provenance, coupures, redémarrage, profils, SQLite, export, contrat HTTPS.
- `tests/ui_tests.cpp` : chargement QML, saisie/scanner HID simulé au clavier, validation par Entrée, clic de démarrage, navigation, arrêt visible et bascule plein écran. Les captures peuvent être produites avec la variable `PILOTAGE_SCREENSHOTS`.

La compilation et les tests ont été exécutés sur **Windows 11, Qt 6.11.2 / MinGW 13.1**. La compilation Linux, les interactions physiques USB/RS-232, un scanner/tactile réels, les commandes sur firmware réel, les mesures et l’intégration au futur serveur cloud restent à qualifier. Le simulateur ne valide pas les fonctions matérielles de sécurité du banc.
