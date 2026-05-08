#ifndef GHOST_H
#define GHOST_H
#include "defs.h"

//ghost functions
void ghost_act(Ghost* ghost);
void ghost_move(Ghost* ghost);
void ghost_haunt(Ghost* ghost);
void* ghost_thread(void* ghost);

#endif //GHOST_H