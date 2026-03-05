CC=gcc
C_FLAGS=-Wall -g -Wno-unused
L_FLAGS=-fsanitize=address,undefined
TARGET = server
TARGETS = client
FILES = ${TARGET}.o
FILE = ${TARGETS}.o

all: ${TARGET} ${TARGETS}

${TARGET} : ${FILES}
	${CC} ${L_FLAGS} -o ${TARGET} ${FILES}

${TARGET}.o: ${TARGET}.c
	${CC} ${C_FLAGS} -o ${TARGET}.o -c ${TARGET}.c

${TARGETS} : ${FILE}
	${CC} ${L_FLAGS} -o ${TARGETS} ${FILE}

${TARGETS}.o: ${TARGETS}.c
	${CC} ${C_FLAGS} -o ${TARGETS}.o -c ${TARGETS}.c


clean:
	rm -f *.o server client
