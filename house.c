#include "defs.h"
#include "helpers.h"
#include "colours.h" 
#include "house.h"
#include "hunter.h"
//contains all logic for house and rooms


void house_init(House* house){
    //init casefile
    house->casefile.collected = 0;
    house->casefile.solved = false;
    sem_init(&house->casefile.mutex, 0, 1);

    house->starting_room = NULL;

    //init hunterlist
    house->hunter_list.size = 0;
    house->hunter_list.capacity = 1; // starting capacity
    house->hunter_list.hunters = calloc(house->hunter_list.capacity, sizeof(Hunter));
}

void house_init_ghost(House* house){
    const enum GhostType* types;
    int no_ghosts = get_all_ghost_types(&types);

    house->ghost.bordom = 0;
    house->ghost.id = DEFAULT_GHOST_ID;
    house->ghost.type = types[rand_int_threadsafe(0,no_ghosts)];
    house->ghost.exited = false;

     //assumes that the van is always at index 0
    Room* init_room = &house->rooms[rand_int_threadsafe(1, house->room_count)]; 

    house->ghost.room = init_room;
    init_room->ghost = &house->ghost;
    log_ghost_init(house->ghost.id, house->ghost.room->name, house->ghost.type);
}

void house_init_hunter(House* house,  char name[], int id, bool smart){
    //same ID check
    for (int i = 0; i < house->hunter_list.size; i++){
        if (id == house->hunter_list.hunters[i].id){
            printf("%sSAME ID ERROR%s", RED, CLEAR);
            return;
        }
    }

    /*consolidated hunter_list_add since we are creating the hunter directly into the list
    * doing this allows all hunters to be cleaned by freeing the list.
    */
    if (house->hunter_list.size == house->hunter_list.capacity){
        hunter_list_grow(&(house->hunter_list));
    }

    Hunter* new = &house->hunter_list.hunters[house->hunter_list.size];
    house->hunter_list.size++;

    new->bordom = 0;
    new->fear = 0;
    new->room = house->starting_room;
    new->exited = false;
    strncpy(new->name, name, MAX_HUNTER_NAME);
    new->id = id; 
    new->device = 1 << rand_int_threadsafe(0,7); //starting device;
    new->file = &house->casefile;
    new->smart = smart;
    room_stack_init(&new->return_path);
    room_stack_init(&new->search_path);
    log_hunter_init(id, new->room->name, name, new->device);
} 

void house_clean (House* house){
    //destroy semephores
    sem_destroy(&house->casefile.mutex);
    for(int i = 0; i < house->room_count; i++){
        if(house->rooms[i].active){
            room_clean(&house->rooms[i]);
        }
    }

    //free all hunters, they are all stored in one big chunk of memory
    free(house->hunter_list.hunters);
    //no need to free hunter lists since they should be destroyed on exit
}

//room functions
void room_init(Room* room, const char* name, bool is_exit){
    strlcpy(room->name, name, MAX_ROOM_NAME);
    room->evidence = 0;
    room->exit = is_exit;
    room->ghost = NULL;
    room->active = true;
    room->connection_count = 0;
    room->hunter_count = 0;
    room->evidence = 0;
    sem_init(&room->mutex_door, 0, 1);
    sem_init(&room->mutex_evidence, 0, 1);
    sem_init(&room->mutex_checking, 0, 1);


    //for some reason the memory was not acessible without this ???
    for (int i = 0; i < MAX_CONNECTIONS; i++) {
        room->connections[i] = NULL; 
    }
    for (int i = 0; i < MAX_ROOM_OCCUPANCY; i++) {
        room->hunters[i] = NULL; 
    }
}

void room_connect(Room* a, Room* b) {
    int i = 0, j = 0;
    //get insert points
    while (i < MAX_CONNECTIONS && a->connections[i] != NULL)
        i++;

    while (j < MAX_CONNECTIONS && b->connections[j] != NULL)
        j++;

    //insert only if both have space
    if (i < MAX_CONNECTIONS && j < MAX_CONNECTIONS) {
        a->connections[i] = b;
        a->connection_count++;

        b->connections[j] = a;
        b->connection_count++;

    }
}

void room_clean(Room* room){
    sem_destroy(&room->mutex_door);
    sem_destroy(&room->mutex_evidence);
    sem_destroy(&room->mutex_checking);
}

void hunter_list_grow(HunterList* list) {
    //make new space
    Hunter* new = calloc(list->capacity*2, sizeof(Hunter));

    //copy elements
    for (int i = 0; i< list->size; i++){
        new[i] = list->hunters[i];
    }

    free(list->hunters);
    list->hunters = new;
    list->capacity *=2;
}

