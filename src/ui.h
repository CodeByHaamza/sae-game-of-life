#ifndef UI_H
#define UI_H

#include "pattern.h"

/* L'interface plein écran. Sans motif, elle s'ouvre sur le menu. Rend le code de sortie du programme. */
int ui_run(const Pattern *start, bool wrap);

#endif
