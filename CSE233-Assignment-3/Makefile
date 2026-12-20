CC = gcc
CFLAGS = -Wall -Wextra -g

TARGET = minishell
OBJECTS = main.o executor.o builtins.o variables.o command.o shell.tab.o lex.yy.o

all: $(TARGET)

# Link all object files into a single minishell executable
$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) $(OBJECTS) -o $(TARGET)

# Bison: -d also creates shell.tab.h with the token numbers
shell.tab.c shell.tab.h: shell.y
	bison -d shell.y

# Flex: creates lex.yy.c (it includes shell.tab.h)
lex.yy.c: shell.l shell.tab.h
	flex shell.l

main.o: main.c command.h executor.h builtins.h
	$(CC) $(CFLAGS) -c main.c

executor.o: executor.c executor.h command.h builtins.h variables.h
	$(CC) $(CFLAGS) -c executor.c

builtins.o: builtins.c builtins.h executor.h
	$(CC) $(CFLAGS) -c builtins.c

variables.o: variables.c variables.h command.h executor.h
	$(CC) $(CFLAGS) -c variables.c

command.o: command.c command.h
	$(CC) $(CFLAGS) -c command.c

shell.tab.o: shell.tab.c command.h
	$(CC) $(CFLAGS) -c shell.tab.c

lex.yy.o: lex.yy.c shell.tab.h command.h
	$(CC) $(CFLAGS) -c lex.yy.c

run: all
	./$(TARGET)

test: all
	bash tests/run_tests.sh

clean:
	rm -f $(TARGET) $(TARGET).exe $(OBJECTS) shell.tab.c shell.tab.h lex.yy.c
	rm -rf tests/output

.PHONY: all run test clean
