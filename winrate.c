// runner.c
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>

static volatile int hunterWins = 0;
static volatile int ghostWins = 0;

void handle_sigusr1(int sig) {
    (void)sig; // unused
    hunterWins++;

}

void handle_sigusr2(int sig) {
    (void)sig; // unused
    ghostWins++;

}

int main(int argc, char *argv[]) {
    int runs = 30;
    char hunters[16] = "4";
    int smart = 0;
    

    for (int i = 0; i<argc; i++){
        if (strcmp(argv[i], "--runs") == 0 && i+1 < argc){
            runs = atol(argv[i+1]);       
            i++;
        }
        else if (strcmp(argv[i], "--hunters") == 0 && i+1 < argc){
            strncpy(hunters, argv[i+1], sizeof(hunters));    
            i++;
        }
        else if (strcmp(argv[i], "--smart") == 0){
            smart = 1;
        }
    }

     
    // int outputs[runs];
    signal(SIGUSR1, handle_sigusr1);
    signal(SIGUSR2, handle_sigusr2);

    for (int i = 0; i<runs; i++){
        int fork_id = fork();
        if (fork_id < 0) {
            printf("fork failed");
            exit(1);
        }

        if (fork_id == 0){
            // CHILD:
            smart ? execl("./p1", "./p1", "--report", "--auto", hunters, "--smart", NULL) : execl("./p1", "./p1", "--report", "--auto", hunters, NULL);
            exit(1);
            
        }
        int status;
        wait(&status); 
        // outputs[i] = status;
    }


    printf("\nRESULTS: \n");
    printf("Hunter wins: %d\n", hunterWins);
    printf("Ghost wins:  %d\n", ghostWins);
    // for (int i =0; i<runs; i++){
    //     printf("%2d", outputs[i]);
    // }
    return 0;
}
