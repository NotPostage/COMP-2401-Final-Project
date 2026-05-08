#include "defs.h"
#include "helpers.h" 
#include "colours.h"
#include "house.h"
#include "ghost.h"
#include "hunter.h"


#include <unistd.h>
#include <signal.h>

void print_end(House* house){
    EvidenceByte e;
    const char* detected = "Not Enough Evidence";
    if(evidence_is_valid_ghost(house->casefile.collected)){
        detected = ghost_to_string(house->casefile.collected);
    }
    char* color;

    printf("\nGhost: %s%s%s\n\n", BLUE, ghost_to_string(house->ghost.type), CLEAR);

    printf("Hunters:\n");
    for (int i = 0; i<house->hunter_list.size;i++){
        Hunter hunter = house->hunter_list.hunters[i];
        switch (hunter.exitReason)
        {
        case LR_EVIDENCE:
            color = BLUE;
            break;
        case LR_AFRAID:
            color = RED;
            break;
        case LR_BORED:
            color = GREEN;
            break;
        default:
            break;
        }
        printf("%-10s - Exit reason: %s%s%s\n", hunter.name, color, exit_reason_to_string(hunter.exitReason), CLEAR);
    }

    printf("Evidence detected:\n");
    for( int i = 0; i<7; i++){
        e = 1 << i;
        printf("%-10s {%s%s%s}\n", evidence_to_string(e), RED, ((house->casefile.collected & e) > 0) ? "X" : " ", CLEAR);
    }

    printf("\nGhost Detected:\t%s%s%s\n", house->ghost.type == house->casefile.collected ? BLUE : RED
        , detected, CLEAR);
}


int main(int argc, char *argv[]){
    int reporting = 0;
    int init = 0;
    int init_count = 4;
    bool smart = false;
    // detect --report and --auto flag
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--report") == 0) {
            reporting = 1;
        }
        else if (strcmp(argv[i], "--auto") == 0) {
            init = 1;
            if (i + 1 < argc) {
                init_count = atoi(argv[i + 1]);
                i++; // skip past in args checking
            }
        } 
        else if (strcmp(argv[i], "--smart") == 0) {
            smart = true;
        } 
    }

    char name[MAX_HUNTER_NAME];
    int id;

    // 1. Initialize a House structure.
    House willow;
    house_init(&willow);
    // 2. Populate the House with rooms using the provided helper function.
    house_populate_rooms(&willow);
    

    // 3. Initialize all of the ghost data and hunter_list.
    house_init_ghost(&(willow));

    //auto init
    if(init){
        for (int i =0;i<init_count; i++){
            sprintf(name, "Hunter %d", i+1);
            house_init_hunter(&willow, name, i+1, smart);
        }
    }


    else{
        while (1){
            printf("What is this hunters name \n");
            // scanf("%49s", name);
            fgets(name, MAX_HUNTER_NAME, stdin);
            name[strcspn(name, "\n")] = '\0';        
            if (strcmp(name, "done") == 0){
                break;
            }
            printf("What is this hunters ID \n");
            scanf("%d", &id);
            getchar(); // steals the newline to prevent fgets from breakign
            house_init_hunter(&willow, name, id, smart);
        }
    }

    // 4. Create threads for the ghost and each hunter.
    pthread_create(&(willow.ghost.thread_id) , NULL, ghost_thread, &willow.ghost);
    for (int i = 0; i<willow.hunter_list.size; i++){
        pthread_create(&(willow.hunter_list.hunters[i].thread_id), NULL, hunter_thread, &(willow.hunter_list.hunters[i]));
    }

    // 5. Wait for all threads to complete.
    pthread_join(willow.ghost.thread_id, NULL); 
    for (int i = 0; i<willow.hunter_list.size; i++){
        pthread_join(willow.hunter_list.hunters[i].thread_id, NULL);
    }

    // 6. Print final results to the console:
    //      - Type of ghost encountered.
    //      - The reason that each hunter exited
    //      - The evidence collected by each hunter and which ghost is represented by that evidence.
    print_end(&willow);

    //get if the hunters won
    bool win = willow.casefile.solved;

    // 7. Clean up all dynamically allocated resources and call sem_destroy() on all semaphores.
    house_clean(&willow);

     
    if (reporting) {
        int parent = getppid();
        if (win) {
            printf("win\n");
            fflush(stdout);
            kill(parent, SIGUSR1);   // report hunter win
        } else {
            printf("loss\n");
            fflush(stdout);
            kill(parent, SIGUSR2);   // report ghost win
        }
    }

    return 0;
}
