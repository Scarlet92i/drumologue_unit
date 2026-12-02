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

- LFO 1 : vibrato sur la hauteur (±1 demi-ton maximum).
- LFO 2 : modulation du filtre (±4 octaves maximum).

## Recompiler (avec Docker, méthode officielle Korg)
```
cd logue-sdk/docker && ./build_image.sh
cd .. && ./docker/run_cmd.sh build drumlogue/lfo-lead
```
Le résultat est dans `platform/drumlogue/lfo-lead/lfo_lead.drmlgunit`.

## Tester le son sur ordinateur (sans drumlogue)
```
cd test && g++ -O2 -I.. -I../../common render_test.cc -o render_test && ./render_test
```
Cela génère `test/demo.wav`.
