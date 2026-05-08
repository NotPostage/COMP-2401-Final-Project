# Assignment 2, Data Entry, but with pointers 

## Credits
Author: Udara Leelaratna, SN 101353385

## Functionality


## Build/run
Make sure to extract all files in a directory with no conflicting makefiles.
Type `make`, this will result in an executable called p1, run `./p1` to run
(optional arguments):
`--auto (integer value)` auto inits x hunters where x is the input integer (defaults to 4 if faulty or empty value)
`-- smart` enages improved behavior for hunters (bettwer pathfinding and tool switching)
`--reporting` terminates with signal SIGUSR1 to define a win and SIGUSR2 to define a loss


## Bonuses
Improved Behaviour:
    To use improved behavior run `p1 --smart`

    Swap logic:
    Make sure that the tool is not for a clue we have already solved 
    make sure the sum of the tool and the current evidence can be used to find an existing type of ghost

    Move logic:
    Make a path beforehand, score rooms in a psudo DFS. Check all room neighors, select the most desired, repeat until reaching the path limit.
    the path limit is dynamically set to 1/2 boredom -1 (or 1) to make sure the hunter can swap tools 
    (increases winrate from ~25% to ~60%; 
    when ENTITY_BOREDOM_MAX = 20, HUNTER_FEAR_MAX = 5, hunters = 4)

Arguments and Multiprocessing:
    type `make win` to make the winrate checker. this will result in an executable called win, run `./win` to run
    (optional arguments):
    `--runs (integer value)` changes the number of sims run to the value entered (default 30)
    `--hunters (integer value)` changes the number of hunters in each sim to the value entered (default 4)
    `-- smart` enages improved behavior for hunters in all sims (bettwer pathfinding and tool switching)




## Reflection

### threads
Divide cpu times between multiple functions running in (somewhat) parallel

### semephores 
help to lock things to keep the data threads are working with in sync
evil
have to be destroyed, no way to check they are destroyed

### planning
made diagrams of structures and how they refer to thier fields
drawing memory was helpful when making the dynamci array

originally I had just house.c. 
I split it into house, ghost and hunter. 
this made searching my files easier and that I had to compile fewer lines when I changed a function definition. 
I also whanted to split defs.h but that led to circular dependencies in the makefile that meant it wasnt anymore efficient than having 1 big defs.h

With how I designed structure ghost and hunter_list are stored in the house and hunters are stored in a single block array in heap. 
thus i consolidated initialising and passing ghost to just creating ghost in the house
and I consolidated initialising hunter and passing it to an add function into just doing it all at once.

### notable problems I solved
The third semephore `mutex checking` in rooms.
This solves a very niche race condition that I was getting every ~10 runs.
imagine ghost locks the door semephore at t=0 and increments bordom;
it has to open that door (t=1) before it can call ghost_move since that relies on the same semephore. 
In that time (t=2) a hunter can move into that room.
The ghost then calls its log function from ghost_idle or ghost_haunt at t=3.
Then the log verifier thinkgs the ghost saw a hunter, but didnt reset its boredom.

    
### works cited 
    main.c 67-68 - assignment 2
    A lot of my code is probably similar to A3 and A4, but I wanted to code it from the ground up since a lot of my structures were more complex.
