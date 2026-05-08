OPT = -Wall -g
OBJ = main.o helpers.o house.o hunter.o ghost.o
WIN = winrate.o

p1: $(OBJ) $(WIN)
	gcc $(OPT) -o p1 $(OBJ)

win: $(WIN)
	gcc $(OPT) -o win $(WIN)

main.o: main.c defs.h colours.h house.h ghost.h hunter.h
	gcc $(OPT) -c main.c

helpers.o : helpers.c helpers.h defs.h
	gcc $(OPT) -c helpers.c

house.o : house.c helpers.h defs.h colours.h house.h hunter.h
	gcc $(OPT) -c house.c 

hunter.o : hunter.c helpers.h defs.h hunter.h
	gcc $(OPT) -c hunter.c 

ghost.o : ghost.c helpers.h defs.h ghost.h
	gcc $(OPT) -c ghost.c 

winrate.o : winrate.c
	gcc $(OPT) -c winrate.c

clean: 
	rm -rf $(OBJ) $(WIN) p1 win log_*.csv

