# LFO Lead — synthé lead pour drumlogue (piste multi engine)

## Installer sur le drumlogue
1. Branche le drumlogue en USB et passe-le en mode stockage de masse (voir la section USB du manuel) : il apparaît comme une clé USB sur l'ordinateur.
2. Copie `lfo_lead.drmlgunit` dans le dossier `Units/Synths/`.
3. Éjecte le disque proprement, puis redémarre le drumlogue.
4. Sur une piste multi engine, choisis le type **USER** puis **LFO Lead**.

## Potards
| Page | Potard A | Potard B | Potard C | Potard D |
|---|---|---|---|---|
| 1 | PITCH (±24 demi-tons) | DECAY (100 % = son tenu) | DRIVE | REVERB (mix) |
| 2 | WAVE (SAW/SQR/TRI/SIN) | CUTOFF | RESO | GLIDE |
| 3 | VIB RATE (LFO 1) | VIB DEPTH | FLT RATE (LFO 2) | FLT DEPTH |
| 4 | VIB WAVE | FLT WAVE | REV SIZE | VOLUME |

- LFO 1 : vibrato sur la hauteur. VIB DEPTH suit une courbe douce : 30 % ≈ ±⅓ de demi-ton (vibrato léger), 45 % ≈ ±1 demi-ton (trille), 100 % = ±1 octave (sirène).
- LFO 2 : modulation du filtre (±4 octaves maximum).

## Presets
| # | Nom | Idée |
|---|---|---|
| 0 | INIT | réglage de départ |
| 1 | CLEAN LEAD | scie simple et tenue, vibrato léger |
| 2 | ACID | filtre bas, résonance forte, decay court, glide |
| 3 | WOBBLE | une octave plus bas, LFO du filtre rapide et profond |
| 4 | SOFT FLUTE | sinus doux, glide, beaucoup de reverb |
| 5 | DIRTY SQR | carré avec drive à fond |
| 6 | SPACE | son tenu, filtre qui respire lentement, très grande reverb |
| 7 | BLIP | sinus très court et aigu |
| 8 | SIREN | vibrato lent d'une octave |
| 9 | PLUCK | note pincée courte (house/trance) |
| 10 | G-FUNK | sinus aigu, portamento et vibrato (style West Coast) |
| 11 | CHIPTUNE | carré brut, trille rapide en LFO carré (son de console 8 bits) |
| 12 | DUB SIREN | sirène dub : LFO en dents de scie descendantes, grosse reverb |

Un preset charge un ensemble de réglages, que tu peux ensuite modifier avec les potards. Pour garder tes propres réglages, sauvegarde-les dans un kit du drumlogue.

## Recompiler (avec Docker, méthode officielle Korg)
```
cd logue-sdk/docker && ./build_image.sh
cd .. && ./docker/run_cmd.sh build drumlogue/lfo-lead
```
Le résultat est dans `platform/drumlogue/lfo-lead/lfo_lead.drmlgunit`.

## Tester le son sur ordinateur (sans drumlogue)
Depuis le dossier du synthé placé dans `logue-sdk/platform/drumlogue/` :
```
g++ -O2 -std=gnu++14 -I. -I../common test/render_test.cc -o render_test && ./render_test
```
Cela joue une mélodie sur chaque preset et génère `demo.wav`.
