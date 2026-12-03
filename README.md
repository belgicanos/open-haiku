# Aquarium vivant — atelier IA

Prototype local de l’interface de création du spectacle : trois groupes répondent à un questionnaire guidé, puis l’interface propose trois histoires à écouter et à choisir.

## Lancer localement

Depuis ce dossier, pour le mode simple :

```bash
python3 -m http.server 4173
```

Puis ouvrir http://localhost:4173.

Le mode démo génère des propositions locales sans clé API. Pour brancher une IA, ouvrir `Configuration IA` et indiquer un endpoint local qui accepte :

Pour le mode atelier partagé (3 ordinateurs + console), utiliser le serveur local intégré :

```bash
node server.js
```

Les trois navigateurs doivent ouvrir l’adresse IP locale du Mac Studio, par exemple `http://192.168.1.20:4173`. La console atelier ouvre `/` et les groupes ouvrent `/group.html?group=1`, `/group.html?group=2` et `/group.html?group=3`.

Les clés API restent dans le terminal du Mac Studio :

```bash
export OPENROUTER_API_KEY="..."
export SUNOAPI_KEY="..."
export SUNOAPI_CALLBACK_URL="https://TON-DOMAINE-PUBLIC/api/music/callback"
node server.js
```

Le serveur appelle les trois modèles OpenRouter en parallèle et garde les clés hors du navigateur. Les modèles économiques par défaut sont `openai/gpt-oss-20b`, `mistralai/mistral-small-3.2-24b-instruct` et `deepseek/deepseek-chat`. Le TTS est manuel par histoire et utilise Kokoro via OpenRouter.

Après avoir choisi une histoire, le dashboard propose une génération SunoAPI.org avec confirmation. La génération est asynchrone : le serveur suit le `taskId`, récupère le premier résultat MP3 quand Suno répond, puis l’ajoute à la session. L’import manuel MP3/WAV/M4A reste disponible à tout moment. La clé `SUNOAPI_KEY` est celle fournie par SunoAPI.org, pas une clé Suno officielle.

SunoAPI.org exige un callback public. Une adresse `127.0.0.1` ne fonctionne pas. Pour un test local, expose le port avec Cloudflare Tunnel (`cloudflared tunnel --url http://localhost:4173`), puis utilise l’URL HTTPS reçue avec `/api/music/callback` dans `SUNOAPI_CALLBACK_URL`.

La version avancée conserve les sessions dans `data/open-haiku.sqlite`, les médias dans `data/media/` et les sketches dans `data/sketches/`. Le dashboard permet de créer une nouvelle session, créer chaque TTS, importer une chanson, générer une timeline locale, modifier ses repères et demander un sketch Arduino.

L’analyse audio locale utilise automatiquement MLX Whisper s’il est installé. Sinon, elle produit une première estimation par phrase à partir de la durée du fichier. Installation optionnelle sur le Mac Studio :

```bash
python3 -m pip install mlx-whisper
```

Le paquet fournit la commande `mlx_whisper` (et non `python3 -m mlx_whisper`). Le serveur l’utilise automatiquement ; pour changer son emplacement, définir `MLX_WHISPER_BIN`.

```json
{
  "prompt": "...",
  "groups": [
    {"name": "Les explorateurs", "answers": ["..."]}
  ]
}
```

L’endpoint doit répondre avec `{ "stories": [{ "tag": "...", "title": "...", "text": "..." }] }`.

Le sketch matériel de référence est `hardware/ORBIS_petite_scene/ORBIS_petite_scene.ino` lorsqu’il sera copié dans le projet ; l’original fourni est conservé séparément et n’est pas écrasé par la génération.
