#ifndef HOUSE_H
#define HOUSE_H
#include "defs.h"
//house functions
void house_init(House* house);
void house_clean (House* hosuse);
void house_init_hunter(House* house, char name[], int id, bool smart);
void house_init_ghost(House* house);

//room functions
void room_init( Room* room, const char* name, bool is_exit);
void room_connect( Room* a,  Room* b); // Bidirectional connection
void room_clean(Room* room);

//hunter list functions
void hunter_list_grow(HunterList* list);

#endif // HOUSE_H