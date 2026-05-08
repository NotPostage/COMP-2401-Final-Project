#include "defs.h"
#include "helpers.h"
#include "ghost.h"

void* ghost_thread(void* ghost){
    while (!((Ghost*)ghost)->exited) {
        ghost_act((Ghost*) ghost);
    }

    return NULL;
}

void ghost_act(Ghost* ghost){
    int act = rand_int_threadsafe(0,3); 
    //lock room to avoid race between bordom and hunter enter/exit
    sem_wait(&ghost->room->mutex_checking);
    sem_wait(&ghost->room->mutex_door);

    if (ghost->room->hunter_count >= 1){
        ghost->bordom = 0;
        sem_post(&ghost->room->mutex_door);
        switch (act){
        case 0:
            // printf("\nhaunting\t");
            ghost_haunt(ghost);
            break;
        default:
        // printf("\nidling\t");
            log_ghost_idle(ghost->id, ghost->bordom, ghost->room->name);
            break;
        }
        sem_post(&ghost->room->mutex_checking);
    }
    else{
        ghost->bordom++;
        
        //leave condition
        if (ghost->bordom > ENTITY_BOREDOM_MAX){
            ghost->room->ghost = NULL;
            ghost->exited = true;
            log_ghost_exit(ghost->id, ghost->bordom, ghost->room->name);
            sem_post(&ghost->room->mutex_door);
            sem_post(&ghost->room->mutex_checking);
            return;
        } 
        sem_post(&ghost->room->mutex_door);
        switch (act){
        case 0:
            // printf("\nhaunting\t");
            ghost_haunt(ghost);
            sem_post(&ghost->room->mutex_checking);
            break;
        case 1:
            // printf("\nmoving\t\t");
            sem_post(&ghost->room->mutex_checking);
            ghost_move(ghost);
            break;
        default:
            // printf("\nidling\t");
            log_ghost_idle(ghost->id, ghost->bordom, ghost->room->name);
            sem_post(&ghost->room->mutex_checking);
            break;
        }
    }
    
}

void ghost_move(Ghost* ghost){
    //get targets
    Room* curr = ghost->room;
    Room* next = ghost->room->connections[rand_int_threadsafe(0,ghost->room->connection_count)];
    if(next->exit){ //he will not be allowed in the starting room
        log_ghost_idle(ghost->id, ghost->bordom, ghost->room->name);
        return;
    }

    //name order to avoid DL 
    Room* a = next;
    Room* b = curr;
    if (strncmp(curr->name, next->name, MAX_ROOM_NAME) > 0){
        a = curr; 
        b = next;
    }

    // Lock both rooms to avoid race conditions
    sem_wait(&a->mutex_door);
    sem_wait(&b->mutex_door);

    // Remove from current room
    curr->ghost = NULL;

    // Add to next room
    next->ghost = ghost;
    ghost->room = next;

    log_ghost_move(ghost->id, ghost->bordom, curr->name, next->name);

    sem_post(&a->mutex_door);
    sem_post(&b->mutex_door);
}


void ghost_haunt(Ghost* ghost){
    EvidenceByte put = 0;

    while (put == 0){
        put = ghost->type & (1 << rand_int_threadsafe(0,7));
    }

    sem_wait(&(ghost->room->mutex_evidence));
    ghost->room->evidence |= put;
    log_ghost_evidence(ghost->id, ghost->bordom, ghost->room->name, put);
    sem_post(&(ghost->room->mutex_evidence));
}

