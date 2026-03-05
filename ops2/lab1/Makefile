all: stag1
stage1: stag1.c	
	gcc -Wall -fsanitize=address,undefined -o stage1 stag1.c
stage2 : stage2.c
	gcc -Wall -fsanitize=address,undefined -o stage2 stage2.c
.PHONY: clean all
stage3 : stage3.c
	gcc -Wall -fsanitize=address,undefined -o stage3 stage3.c
pipes_stage1 : pipes_stage1.c
	gcc -Wall -fsanitize=address,undefined -o pipes_stage1 pipes_stage1.c
task1 : task1.c
	gcc -Wall -fsanitize=address,undefined -o task1 task1.c
task2 : task2.c
	gcc -Wall -fsanitize=address,undefined -o task2 task2.c
task3 : task3.c
	gcc -Wall -fsanitize=address,undefined -o task3 task3.c
task4 : task4.c
	gcc -Wall -fsanitize=address,undefined -o task4 task4.c
clean:
	rm stage1