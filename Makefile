#
# Shell - a Unix shell in C++
#
CC= g++
CCFLAGS= -g -std=c++17
WARNFLAGS= -Wall -Wextra -pedantic

LEX=flex -l
YACC=bison -y -d -t --debug

all: shell

lex.yy.o: shell.l 
	$(LEX) -o lex.yy.cc shell.l
	$(CC) $(CCFLAGS) -c lex.yy.cc

y.tab.o: shell.y
	$(YACC) -o y.tab.cc shell.y
	$(CC) $(CCFLAGS) -c y.tab.cc

PipeCommand.o: PipeCommand.cc PipeCommand.hh
	$(CC) $(CCFLAGS) $(WARNFLAGS) -c PipeCommand.cc

SimpleCommand.o: SimpleCommand.cc SimpleCommand.hh
	$(CC) $(CCFLAGS) $(WARNFLAGS) -c SimpleCommand.cc

ListCommands.o: ListCommands.cc ListCommands.hh
	$(CC) $(CCFLAGS) $(WARNFLAGS) -c ListCommands.cc

Command.o: Command.cc Command.hh
	$(CC) $(CCFLAGS) $(WARNFLAGS) -c Command.cc

Shell.o: Shell.cc Shell.hh
	$(CC) $(CCFLAGS) $(WARNFLAGS) -c Shell.cc

IfCommand.o: IfCommand.cc IfCommand.hh
	$(CC) $(CCFLAGS) $(WARNFLAGS) -c IfCommand.cc

WhileCommand.o: WhileCommand.cc WhileCommand.hh
	$(CC) $(CCFLAGS) $(WARNFLAGS) -c WhileCommand.cc

ForCommand.o: ForCommand.cc ForCommand.hh
	$(CC) $(CCFLAGS) $(WARNFLAGS) -c ForCommand.cc



shell: y.tab.o lex.yy.o Shell.o PipeCommand.o SimpleCommand.o ListCommands.o Command.o IfCommand.o WhileCommand.o ForCommand.o
	$(CC) $(CCFLAGS) $(WARNFLAGS) -o shell lex.yy.o y.tab.o Shell.o PipeCommand.o SimpleCommand.o ListCommands.o Command.o IfCommand.o WhileCommand.o ForCommand.o

.PHONY: clean
clean:
	rm -f lex.yy.cc y.tab.cc y.tab.hh shell *.o

