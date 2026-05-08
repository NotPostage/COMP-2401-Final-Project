#include "defs.h"
#include "helpers.h"
#include "hunter.h"

void hunter_act(Hunter* hunter){
    //ghost check

    //lock door 
    sem_wait(&hunter->room->mutex_checking);
    sem_wait(&hunter->room->mutex_door);
    if (hunter->room->ghost != NULL){
        hunter->bordom = 0;
        hunter->fear++;
    }
    else{
        hunter->bordom++;
    }
    sem_post(&hunter->room->mutex_door);

    //exit check
    if (hunter->room->exit){
        room_stack_clean(&hunter->return_path);
        if(hunter->smart){
            room_stack_clean(&hunter->search_path);
            //generate new search path
            hunter_get_path(hunter);
        }
        if(hunter->exit){
            log_return_to_van(hunter->id, hunter->bordom, hunter->fear, hunter->room->name, hunter->device, false);
        }
        hunter->exit = false;
        
        sem_wait(&hunter->file->mutex);
        if (hunter->file->solved){
            hunter_leave(hunter, LR_EVIDENCE);
            sem_post(&hunter->room->mutex_checking);
            sem_post(&hunter->file->mutex);
            return;
        }
        sem_post(&hunter->file->mutex);
        
        //swap
        hunter_swap(hunter);
    }
    
    //laeve checks
    if (hunter->fear > HUNTER_FEAR_MAX){
            hunter_leave(hunter, LR_AFRAID);       
            sem_post(&hunter->room->mutex_checking);     
            return;
        }
    if (hunter->bordom > ENTITY_BOREDOM_MAX){
            hunter_leave(hunter, LR_BORED);
            sem_post(&hunter->room->mutex_checking);
            return;
        }
    
    
    hunter_collect(hunter);
    sem_post(&hunter->room->mutex_checking);
    hunter_move(hunter);
}

void hunter_swap(Hunter* hunter){
    EvidenceByte new = 0;  
        const enum GhostType *masks;
        int val = get_all_ghost_types(&masks);

        sem_wait(&hunter->file->mutex);
        if (hunter->smart){
            while (new == 0 || new == hunter->device || (new & hunter->file->collected) > 0){
                new = 1 << rand_int_threadsafe(0,7);
                //make sure that the tool + evidence can be a ghost mask
                if(hunter->file->solved){
                    continue; //contunue so taht logs dont register a swap to same item
                }

                bool valid = false;
                
                for (int i = 0;  i < val; i++){
                    //if the mask of any ghost does not exclude 
                    //the union of the new device and what is already collected it is a valid device to pick
                    
                    if((masks[i] & (new | hunter->file->collected)) == (new | hunter->file->collected)){
                        valid = true;
                    }
                }
                
                if(!valid){
                    new = 0;
                }
            }
        }
        else{
            new = 1 << rand_int_threadsafe(0,7);
        }
        sem_post(&hunter->file->mutex);
        log_swap(hunter->id, hunter->bordom, hunter->fear, hunter->device, new);
        hunter->device = new;
}

void hunter_leave(Hunter* hunter, enum LogReason reason){
    
    room_stack_clean(&hunter->return_path);
    room_stack_clean(&hunter->search_path);
    sem_wait(&hunter->room->mutex_door);
    for(int i = 0; i<MAX_ROOM_OCCUPANCY; i++){
        if(hunter == hunter->room->hunters[i]){
            hunter->room->hunter_count--;
            hunter->room->hunters[i] = NULL;
            break;
        }

    }
    sem_post(&hunter->room->mutex_door);
    hunter->exited = true;
    hunter->exitReason =reason;
    log_exit(hunter->id, hunter->bordom, hunter->fear, hunter->room->name, hunter->device, reason);
    
}

void hunter_move(Hunter* hunter){
    //get targets
    Room* curr = hunter->room;
    Room* next;
    
    if (hunter->exit && hunter->return_path.head != NULL){
        next = room_stack_pop(&hunter->return_path);
    }
    else{
        if(hunter->smart){
            next = room_stack_pop(&hunter->search_path);
        }
        else{
            next = hunter->room->connections[rand_int_threadsafe(0,hunter->room->connection_count)];
        }
    }

    //name order to avoid DL 
    Room* a = next;
    Room* b = curr;
    if (strncmp(curr->name, next->name, MAX_ROOM_NAME)>0){
        a = curr; 
        b = next;
    }

    // Lock both rooms to avoid race conditions
    sem_wait(&a->mutex_door);
    sem_wait(&b->mutex_door);

    //CHECK if next room has space FIRST
    int next_slot = -1;
    for (int i = 0; i < 8; i++){
        
        if (!next->hunters[i]){
            
            next_slot = i;
            break;
        }
    }

    // Only proceed with move if there's space
    if (next_slot >= 0){
        //clear from curr room
        for(int j = 0; j < MAX_ROOM_OCCUPANCY; j++){
            if(hunter == curr->hunters[j]){
                if (curr->hunter_count > 0){ 
                    curr->hunter_count--;
                }
                curr->hunters[j] = NULL;
                break;
            }
        }
        
        //add to next room
        next->hunter_count++;            
        next->hunters[next_slot] = hunter;
        hunter->room = next;
        
        // Only update path if move succeeded and not exiting
        if(!(hunter->exit)){
            room_stack_add(&hunter->return_path, curr);
        }
        log_move(hunter->id, hunter->bordom, hunter->fear, curr->name, next->name, hunter->device);
    }
    else{
        // Room is full - hunter stays in current room
        // Put the room back on the path if we were exiting
        if(hunter->exit && next != curr){
            room_stack_add(&hunter->return_path, next);
        }
    }

    // Unlock rooms
    sem_post(&b->mutex_door);
    sem_post(&a->mutex_door);
}

void hunter_collect(Hunter* hunter){
    sem_wait(&hunter->room->mutex_evidence);
    EvidenceByte collected = hunter->room->evidence & hunter->device;
    hunter->room->evidence -= collected; //remove the bit
    sem_post(&hunter->room->mutex_evidence);
    if (collected > 0){
        sem_wait(&hunter->file->mutex);
        hunter->file->collected |= collected;
        

        //update solvency
        if(evidence_is_valid_ghost(hunter->file->collected)){
            hunter->file->solved = true;
        }

        sem_post(&hunter->file->mutex);
        if(hunter->exit == false && !hunter->room->exit){
            hunter->exit = true;
            log_return_to_van(hunter->id, hunter->bordom, hunter->fear, hunter->room->name, hunter->device, true);
        }
        log_evidence(hunter->id, hunter->bordom, hunter->fear, hunter->room->name, hunter->device);
    }
    else if(hunter->smart && !hunter->search_path.head){
        hunter->exit = true;
        log_return_to_van(hunter->id, hunter->bordom, hunter->fear, hunter->room->name, hunter->device, true);
    }

    else if (rand_int_threadsafe(0,10) > 7 && hunter->exit == false && !hunter->room->exit){
        hunter->exit = true;
        log_return_to_van(hunter->id, hunter->bordom, hunter->fear, hunter->room->name, hunter->device, true);
    }
}

void hunter_get_path(Hunter* hunter) {
    int steps = hunter->bordom / 2 - 1;
    if (steps < 1) steps = 1;

    Room* path[steps];
    Room* curr = hunter->room;

    for (int i = 0; i < steps; i++) {
        int max_score = -100000;
        Room* best = curr; 

        for (int j = 0; j < curr->connection_count; j++) {
            Room* next = curr->connections[j];
            int score = 0;

            // get hunter count safely
            sem_wait(&next->mutex_door);
            score -= next->hunter_count;  // avoid occupied rooms
            sem_post(&next->mutex_door);

            score += next->connection_count; // prefer central rooms

            // avoid revisiting rooms already in the path
            for (int k = 0; k < i; k++) {
                if (next == path[k]) {
                    score -= 5;
                    break;
                }
            }

            if (score >= max_score) {
                max_score = score;
                best = next;
            }
        }
        path[i] = best;
        curr = best;
    }

    for (int i = steps - 1; i >= 0; i--) {
        if (path[i] == NULL) continue;
        room_stack_add(&hunter->search_path, path[i]);
    }
    return;
}


void* hunter_thread(void* hunter){
    while( !((Hunter *)hunter)->exited){
        hunter_act((Hunter *)hunter);
    }

    return NULL;
}

void hunter_print(Hunter* hunter){
    printf("Name:%10s ID: %05d\n", hunter->name, hunter->id);
}

//roomstack functions
void room_stack_init(RoomStack* room_stack){
    room_stack->head = NULL; 
}
void room_stack_add(RoomStack* room_stack, Room* room){
    RoomNode* new = malloc(sizeof(RoomNode));
    new->room = room;
    new->next = room_stack->head;
    room_stack->head = new;
}

Room* room_stack_pop(RoomStack* room_stack){
    Room* room;
    RoomNode* head = room_stack->head;
    if(!head){
        return NULL;
    }
    room = head->room;

    if(head->next){
        room_stack->head = head->next;
    }
    else{
        room_stack->head = NULL;
    }
    free(head);
    return room;

}

void room_stack_clean(RoomStack* room_stack){
    while(room_stack->head != NULL){
        room_stack_pop(room_stack);
    }
}