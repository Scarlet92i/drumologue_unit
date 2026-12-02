# Acid Line — basse acid façon 303 pour drumlogue (piste multi engine)

## Installer sur le drumlogue
1. Branche le drumlogue en USB et passe-le en mode stockage de masse (voir la section USB du manuel) : il apparaît comme une clé USB sur l'ordinateur.
2. Copie `acid_line.drmlgunit` dans le dossier `Units/Synths/`.
3. Éjecte le disque proprement, puis redémarre le drumlogue.
4. Sur une piste multi engine, choisis le type **USER** puis **Acid Line**.

## Potards
| Page | Potard A | Potard B | Potard C | Potard D |
|---|---|---|---|---|
| 1 | CUTOFF | RESO | ENV MOD | DECAY |
| 2 | PITCH (±24 demi-tons) | WAVE (SAW/SQR) | ACCENT | DRIVE |
| 3 | SLIDE | REVERB (mix) | LFO RATE | LFO DEPTH |
| 4 | LFO WAVE | REV SIZE | VOLUME | — |

- **CUTOFF / RESO** : filtre 4 pôles (24 dB/oct) avec une résonance qui « crie ».
- **ENV MOD** : de combien le filtre s'ouvre au début de chaque note (le « wiou »).
- **DECAY** : vitesse à laquelle le filtre se referme (80 ms à 2,5 s).
- **ACCENT** : intensité de l'accent. Une note de **vélocité ≥ 100** est accentuée : plus forte, filtre plus ouvert, decay plus court. Plusieurs accents rapprochés s'additionnent et font monter le son, comme sur la machine d'origine.
- **SLIDE** : durée du glissé (0 = désactivé). Le glissé se produit quand une nouvelle note commence **avant que la précédente soit relâchée** (notes liées / qui se chevauchent). Les enveloppes ne sont alors pas redéclenchées.
- **LFO** : module le filtre (±3 octaves maximum).
- Sans note du séquenceur, le synthé joue un **Do grave (C2)**. Utilise PITCH (en motion sequence) pour faire une ligne de basse.

## Presets
| # | Nom | Idée |
|---|---|---|
| 0 | INIT | réglage de départ |
| 1 | CLASSIC | la ligne acid de référence |
| 2 | SQUELCH | résonance et ENV MOD très hauts, ça « gicle » |
| 3 | DEEP ACID | carré sombre, decay long, un peu de reverb |
| 4 | RUBBER BASS | basse élastique, peu résonante |
| 5 | SCREAM | une octave plus haut, drive à fond, accent maximal |
| 6 | DUB ACID | beaucoup de grande reverb |
| 7 | WOBBLE ACID | LFO rapide sur le filtre |
| 8 | ACID TECHNO | court, agressif, saturé |
| 9 | MINIMAL BLIP | carré très court et aigu (minimal / micro-house) |
| 10 | GOA SQUELCH | aigu, très résonant, LFO lent (psytrance / goa) |
| 11 | LO-FI BASS | carré sombre et saturé, peu de résonance |

Un preset charge un ensemble de réglages, que tu peux ensuite modifier avec les potards. Pour garder tes propres réglages, sauvegarde-les dans un kit du drumlogue.

## Recompiler (avec Docker, méthode officielle Korg)
Copie ce dossier dans `logue-sdk/platform/drumlogue/`, puis :
```
cd logue-sdk/docker && ./build_image.sh
cd .. && ./docker/run_cmd.sh build drumlogue/acid-line
```
Le résultat est dans `platform/drumlogue/acid-line/acid_line.drmlgunit`.

## Tester le son sur ordinateur (sans drumlogue)
Depuis le dossier du synthé placé dans `logue-sdk/platform/drumlogue/` :
```
g++ -O2 -std=gnu++14 -I. -I../common test/render_test.cc -o render_test && ./render_test
```
Cela joue un motif acid (avec accents et slides) sur chaque preset et génère `demo.wav`.
