
#include <stdio.h>
#include <unistd.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/wait.h>

#include "Command.hh"
#include "SimpleCommand.hh"
#include "IfCommand.hh"

IfCommand::IfCommand() {
    _condition = NULL;
    _listCommands =  NULL;
}


// Run condition with command "test" and return the exit value.
int
IfCommand::runTest(SimpleCommand * condition) {
    std::string test = "test";
    condition->_arguments.insert(condition->_arguments.begin(), &test);

    const char ** args = (const char **)malloc((condition->_arguments.size() + 1) * sizeof(char *));

    for (unsigned long i = 0; i < condition->_arguments.size(); i++) {
      args[i] = condition->_arguments[i]->c_str();
    }
    args[condition->_arguments.size()] = NULL;


    int ret = fork();
    if (ret == 0) {
      if (execvp(args[0], (char* const*) args) == -1) {
        fprintf(stderr, "execvp failed inside IfCommand.cc\n");
        exit(1);
      }
    }


    int status;
    waitpid(ret, &status, 0);
    //condition->clear();  // PREVENT MEMEORY LEAK *********

    if (WIFEXITED(status)) {
      return WEXITSTATUS(status);
    }
    return 1;
}

void 
IfCommand::insertCondition( SimpleCommand * condition ) {
    _condition = condition;
}

void 
IfCommand::insertListCommands( ListCommands * listCommands) {
    _listCommands = listCommands;
}

void 
IfCommand::clear() {
}

void 
IfCommand::print() {
    printf("IF [ \n"); 
    this->_condition->print();
    printf("   ]; then\n");
    this->_listCommands->print();
}
  
void 
IfCommand::execute() {
    // Run command if test is 0
    if (runTest(this->_condition) == 0) {
	_listCommands->execute();
    }
}

