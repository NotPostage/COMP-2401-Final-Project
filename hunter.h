#ifndef HUNTER_H
#define HUNTER_H
#include "defs.h"

//hunter functions
void hunter_print(Hunter* hunter);
void hunter_act(Hunter* hunter);
void hunter_collect(Hunter* hunter);
void hunter_move(Hunter* hunter);
void hunter_leave(Hunter* hunter, enum LogReason reason);
void hunter_swap(Hunter* hunter);
void hunter_get_path(Hunter* hunter);
void* hunter_thread(void* hunter);

void room_stack_init(RoomStack* room_stack);
Room* room_stack_pop(RoomStack* room_stack);
void room_stack_add(RoomStack* room_stack, Room* room);
void room_stack_clean(RoomStack* room_stack);


#endif // HUNTER_H