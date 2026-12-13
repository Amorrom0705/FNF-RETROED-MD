# FNF Dad Battle para Mega Drive

Juego de ritmo estilo Friday Night Funkin' para Sega Mega Drive (SGDK 2.x).
Música en PSG a partir del MIDI; el chart sale de la melodía principal.

- Gráficos: flechas genéricas y dos personajes originales (res/gfx, regenerables con `python3 tools/make_sprites.py`, requiere Pillow).
- Controles: cruceta (←↓↑→), START.
- Compilar: sube el repo a GitHub; Actions genera `out/rom.bin` (pestaña Actions → artefacto).
- Cambiar canción: sustituye `assets/dad_battle.mid` (mismas pistas) y vuelve a lanzar la acción.
