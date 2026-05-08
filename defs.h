#ifndef DEFS_H
#define DEFS_H

#include <stdbool.h>
#include <semaphore.h>
#include <pthread.h>

//required in every c file, so putting here
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
    You are free to rename all of the types and functions defined here.

    The ghost ID must remain the same for the validator to work correctly.
*/

#define MAX_ROOM_NAME 64
#define MAX_HUNTER_NAME 64
#define MAX_ROOMS 24
#define MAX_ROOM_OCCUPANCY 8
#define MAX_CONNECTIONS 8
#define ENTITY_BOREDOM_MAX 20
#define HUNTER_FEAR_MAX 5
#define DEFAULT_GHOST_ID 68057

typedef unsigned char EvidenceByte; // Just giving a helpful name to unsigned char for evidence bitmasks

enum LogReason {
    LR_EVIDENCE = 0,
    LR_BORED = 1,
    LR_AFRAID = 2
};

enum EvidenceType {
    EV_EMF          = 1 << 0,
    EV_ORBS         = 1 << 1,
    EV_RADIO        = 1 << 2,
    EV_TEMPERATURE  = 1 << 3,
    EV_FINGERPRINTS = 1 << 4,
    EV_WRITING      = 1 << 5,
    EV_INFRARED     = 1 << 6,
};

enum GhostType {
    GH_POLTERGEIST  = EV_FINGERPRINTS | EV_TEMPERATURE | EV_WRITING,
    GH_THE_MIMIC    = EV_FINGERPRINTS | EV_TEMPERATURE | EV_RADIO,
    GH_HANTU        = EV_FINGERPRINTS | EV_TEMPERATURE | EV_ORBS,
    GH_JINN         = EV_FINGERPRINTS | EV_TEMPERATURE | EV_EMF,
    GH_PHANTOM      = EV_FINGERPRINTS | EV_INFRARED    | EV_RADIO,
    GH_BANSHEE      = EV_FINGERPRINTS | EV_INFRARED    | EV_ORBS,
    GH_GORYO        = EV_FINGERPRINTS | EV_INFRARED    | EV_EMF,
    GH_BULLIES      = EV_FINGERPRINTS | EV_WRITING     | EV_RADIO,
    GH_MYLING       = EV_FINGERPRINTS | EV_WRITING     | EV_EMF,
    GH_OBAKE        = EV_FINGERPRINTS | EV_ORBS        | EV_EMF,
    GH_YUREI        = EV_TEMPERATURE  | EV_INFRARED    | EV_ORBS,
    GH_ONI          = EV_TEMPERATURE  | EV_INFRARED    | EV_EMF,
    GH_MOROI        = EV_TEMPERATURE  | EV_WRITING     | EV_RADIO,
    GH_REVENANT     = EV_TEMPERATURE  | EV_WRITING     | EV_ORBS,
    GH_SHADE        = EV_TEMPERATURE  | EV_WRITING     | EV_EMF,
    GH_ONRYO        = EV_TEMPERATURE  | EV_RADIO       | EV_ORBS,
    GH_THE_TWINS    = EV_TEMPERATURE  | EV_RADIO       | EV_EMF,
    GH_DEOGEN       = EV_INFRARED     | EV_WRITING     | EV_RADIO,
    GH_THAYE        = EV_INFRARED     | EV_WRITING     | EV_ORBS,
    GH_YOKAI        = EV_INFRARED     | EV_RADIO       | EV_ORBS,
    GH_WRAITH       = EV_INFRARED     | EV_RADIO       | EV_EMF,
    GH_RAIJU        = EV_INFRARED     | EV_ORBS        | EV_EMF,
    GH_MARE         = EV_WRITING      | EV_RADIO       | EV_ORBS,
    GH_SPIRIT       = EV_WRITING      | EV_RADIO       | EV_EMF,
};

typedef struct Room Room;
typedef struct RoomNode RoomNode;

typedef struct CaseFile {
    EvidenceByte collected; // Union of all of the evidence bits collected between all hunters
    bool         solved;    // True when >=3 unique bits set
    sem_t        mutex;     // Used for synchronizing both fields when multithreading
} CaseFile;

// Implement here based on the requirements, should be allocated to the House structure
typedef struct Ghost {
    enum GhostType  type;
    int             bordom;
    int             id;
    Room* room;
    bool exited;
    pthread_t   thread_id;
} Ghost;

//roomstack parts
struct RoomNode{
    Room*       room;
    RoomNode*   next;
};

typedef struct{
    RoomNode*   head;
} RoomStack;

typedef struct Hunter{
    char name[MAX_HUNTER_NAME];
    int id;
    Room* room;
    RoomStack return_path;
    bool exit;

    int fear;
    int bordom;
    enum EvidenceType device;

    pthread_t thread_id; 
    enum LogReason exitReason;
    bool exited;
    CaseFile* file;

    bool smart;
    RoomStack search_path;
} Hunter;

//dynamic array
typedef struct HunterList{
    int size;
    int capacity;
    Hunter* hunters; //memlocation at start of list
    
} HunterList;

// Implement here based on the requirements, should all be allocated to the House structure
struct Room{
    char        name[MAX_ROOM_NAME];

    Room*       connections[MAX_CONNECTIONS];
    int         connection_count;
    Ghost*      ghost;

    Hunter*     hunters[MAX_ROOM_OCCUPANCY];
    int         hunter_count;

    bool        exit;
    EvidenceByte evidence;

    sem_t       mutex_door;
    sem_t       mutex_evidence;
    sem_t       mutex_checking; //fixes very niche issue, see README
    bool        active;//checks if the room is real, used for room print
};


// Can be either stack or heap allocated
typedef struct House {
    Room*       starting_room; // Needed by house_populate_rooms, but can be adjusted to suit your needs.
    Room        rooms[MAX_ROOMS];
    int         room_count;
    HunterList  hunter_list;
    CaseFile    casefile;
    Ghost       ghost;
} House;

/* The provided `house_populate_rooms()` function requires the following functions.
   You are free to rename them and change their parameters and modify house_populate_rooms()
   as needed as long as the house has the correct rooms and connections after calling it.
*/

#endif // DEFS_H 
