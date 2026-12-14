# Contrat préparé : pilotage-json-v1

La synchronisation est facultative et désactivée par défaut. Aucune URL ou identité de service n’est inventée. Configurer une URL HTTPS et exactement `pilotage-json-v1` dans Réglages seulement après que le serveur respecte ce contrat.

```http
POST /votre/chemin HTTP/1.1
Content-Type: application/json
Idempotency-Key: <testId>
Authorization: Bearer <PILOTAGE_API_TOKEN>
```

Le corps est l’objet JSON exporté, `schemaVersion: 1`. Le header Authorization est absent si la variable d’environnement `PILOTAGE_API_TOKEN` est vide. Le jeton n’est pas stocké dans QSettings, dans SQLite ou dans le journal série. Pour un poste déployé, fournir ce secret via l’environnement du processus ou adapter le client au gestionnaire de secrets du site.

Réponse réussie : statut HTTP 2xx **et** corps JSON :

```json
{"testId":"même UUID que la requête"}
```

Une répétition du même testId doit renvoyer le même acquittement sans créer un deuxième essai. Un simple 204 vide ou un 409 n’est pas considéré comme cet acquittement. Une erreur TLS, un changement de destination HTTP par redirection, une réponse non 2xx ou un testId différent laisse l’essai non acquitté. Le client ne suit pas les redirections et ne désactive jamais la validation du certificat.

Le client envoie un essai à la fois, attend au maximum 15 secondes au niveau du transfert Qt et réessaie avec espacement exponentiel plafonné à 256 secondes (borne de code 300 secondes). La file provient des lignes SQLite terminées, non réconciliées exclues, `synced=0`. Elle reprend au lancement suivant. Les essais incomplets ou interrompus dont l’arrêt est confirmé peuvent être envoyés. Un essai incertain reste local jusqu’à réconciliation.

Si le futur serveur exige une enveloppe, une autre authentification, des pièces jointes ou un autre acquittement, créer un adaptateur explicitement versionné dans `CloudSync`. Ne pas changer silencieusement la signification de `pilotage-json-v1`.

Validation réseau à effectuer avec un serveur de recette : envoyer un PASS simulé ; couper le réseau ; relancer l’application ; vérifier la reprise ; simuler la perte de l’acquittement après insertion serveur ; vérifier une seule ligne distante par testId ; tester certificat non approuvé, 401, 429, 500 et réponse mal formée. Aucun serveur réel n’a été contacté lors de la réalisation.
