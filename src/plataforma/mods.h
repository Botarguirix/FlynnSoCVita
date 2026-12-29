/* Menu MODS, logros locales y ajustes de la consola. Codigo propio. */
#pragma once
typedef struct { int letra, color, tactil, trasero, fps, iconos, vida; } ajustes; extern ajustes g_mods; extern int g_mods_on;
void mods_ini(void); void mods_frame(void); /* tras leer el mando, antes de que lo vea el juego */
void creditos_ini(void); /* dibujar solo lo visible en los creditos; va siempre, con o sin MODS */
