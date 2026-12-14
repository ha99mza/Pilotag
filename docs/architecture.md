# Architecture

```text
Interface QML (4 écrans, arrêt global)
              │
           Backend ─────────── QSettings (profils / qualification)
              │
       TestController ──────── Store / SQLite ───── CloudSync / HTTPS
              │                    │
        CommandEngine          historique / JSON
        │           │
 SerialTransport  SimulatorTransport
 QSerialPort      mêmes octets, réponses fragmentées
 USB / RS-232
```

`protocol.*` ne dépend ni de l’UI ni du port. Il décode l’identification, l’état et les mesures, convertit les unités SI et refuse de traiter les données GB comme celles d’un GPT-9803. La valeur rapportée par MEAS est distincte de la qualification « mesurée ».

`transport.*` isole QSerialPort, les erreurs d’accès et le simulateur. Celui-ci conserve son exécution lors d’une simple fermeture de liaison, et fragmente chaque réponse. Les scénarios sont intentionnels et ne prétendent pas émuler toutes les commandes du catalogue.

`CommandEngine` possède l’unique file FIFO et la requête active. Une priorité est possible pour OFF. Les notifications `bytesWritten` génèrent les entrées TX ; `readyRead` génère RX avant assemblage. Un échec de requête ferme la session : il n’existe aucun identifiant de corrélation permettant de réutiliser une réponse tardive avec certitude. Les événements asynchrones `OK` sont journalisés et ne satisfont jamais une requête. Les réponses de page AUTO, de configuration MANU et de SWEEP complet ont des critères de terminaison explicites ; SWEEP reste exclu du GPT-9803 dans l’interface.

`TestController::start()` est l’unique point de départ d’un essai. Une future entrée relais devra appeler cette méthode avec les mêmes préconditions. La continuation HOLD est distincte, accessible uniquement dans l’état HOLD d’un essai existant. Les réglages mutables de l’UI sont également contrôlés en C++, pas seulement désactivés visuellement.

Le contrôleur distingue :

- état physique (`On`, `Off`, `Hold`, `Unknown`) ;
- phase de collecte (`preparing`, `executing`, `collecting`) ;
- statut enregistré (`STARTING`, `RUNNING`, `STOP_REQUESTED`, `UNKNOWN`, `COMPLETED`, `INTERRUPTED`, `INCOMPLETE`) ;
- verdict (`PENDING`, `PASS`, `FAIL`, `INCOMPLETE`).

La base enregistre métadonnées, résultats par étape et points indépendamment. `reconcile=1` empêche d’oublier un état physique incertain lors d’un redémarrage. Les étapes déjà confirmées restent récupérables. Le temps de fin n’est pas inventé après un crash : il reste null puis indique la réconciliation, pas une estimation de la coupure électrique. Les horodatages des échantillons et les journaux permettent de retrouver le dernier instant connu.

La prise d’un échantillon écrit d’abord sa version indisponible, puis l’amende par clé `(testId, elapsedMs)` à l’arrivée de la réponse. On n’utilise pas l’heure murale pour calculer elapsedMs. Les acquisitions longues / indisponibles ne décalent pas artificiellement le timestamp initial vers celui de la réponse ; `receivedAt` conserve aussi l’heure de réception.

`CloudSync` n’est jamais dans le chemin de démarrage ou de mesure. Il lit un essai terminé non acquitté, effectue un POST HTTPS, puis inscrit l’acquittement en SQLite. Une coupure entre réception serveur et écriture locale provoque un nouvel envoi avec la même clé d’idempotence. Le serveur doit garantir l’unicité de testId.

Le catalogue est une ressource JSON compilée avec les QML ; le manuel PDF reste une référence externe. L’application peut être utilisée hors ligne. Le dossier `.work` est réservé aux vérifications de développement, absent du packaging.
