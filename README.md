# Mes synthés pour Korg drumlogue

Unités utilisateur (logue SDK) pour les pistes multi engine du drumlogue.

| Synthé | Dossier | Description |
|---|---|---|
| LFO Lead | [`lfo-lead/`](lfo-lead/) | Lead mono : oscillateur, filtre résonant, 2 LFO, drive, decay, reverb — 13 presets |
| Acid Line | [`acid-line/`](acid-line/) | Basse acid façon 303 : filtre 4 pôles, ENV MOD, accent, slide — 12 presets |

## Installer un synthé
1. Ouvre le dossier du synthé et télécharge le fichier `.drmlgunit`.
2. Branche le drumlogue en USB en mode stockage de masse.
3. Copie le fichier dans `Units/Synths/`, éjecte, redémarre.
4. Sur une piste multi engine : type **USER**, puis choisis le synthé.

## Recompiler
Chaque dossier se compile avec le [logue SDK de Korg](https://github.com/korginc/logue-sdk) :
copie le dossier dans `logue-sdk/platform/drumlogue/`, puis suis le `LISEZMOI.md` du synthé.
