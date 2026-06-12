#include <stdio.h>
#include <unistd.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/wait.h>

#include "Command.hh"
#include "SimpleCommand.hh"
#include "WhileCommand.hh"

// The environment array. Linux declares this via <unistd.h>, but macOS does
// not, so declare it explicitly for portability across both platforms.
extern char **environ;

WhileCommand::WhileCommand() {
    _condition = NULL;
    _listCommands =  NULL;
}


// Run condition with command "test" and return the exit value.
int
WhileCommand::runTest(SimpleCommand * condition) {
    // Insert test as a new argument in
    if (*(condition->_arguments[0]) != "test") {
      std::string * test = new std::string("test");
      condition->_arguments.insert(condition->_arguments.begin(), test);
    }
    SimpleCommand * s = condition;

    std::vector<std::string> finalArgs;
    for (unsigned long i = 0; i < s->_arguments.size(); i++) {

        // Expand environment variables
        std::string& ogArg = *(s->_arguments[i]);
        std::string str = ogArg;
        size_t startPos = 0;
        startPos = str.find("${", startPos);
        // Find environment variables in the argument
        while (startPos != std::string::npos) {
            //fprintf (stdout, "While loop start\n");
            size_t endPos = str.find("}", startPos + 2);
            if (endPos == std::string::npos) {
                break;
            }
            std::string varName = str.substr(startPos + 2, endPos - startPos - 2);

            std::string varValue = varName;

            bool special_case = false;


            // Search for variable name in the global array
            char ** current = environ;
            while (*current != NULL && !special_case) {
                std::string envEntry = *current;
                size_t equalPos = envEntry.find('=');
                if (equalPos != std::string::npos) {
                    std::string name = envEntry.substr(0, equalPos);
                    if (name == varName) {
                        varValue = envEntry.substr(equalPos + 1);
                        break;
                    }
                }
                current++;
            }

            // Replace the required portion of the string
            str.replace(startPos, endPos - startPos + 1, varValue);
            startPos += varValue.length();
            startPos = str.find("${", startPos);
        }
        finalArgs.push_back(str);
    }

    const char ** args = (const char **)malloc((finalArgs.size() + 1) * sizeof(char *));

    for (unsigned long i = 0; i < finalArgs.size(); i++) {
      args[i] = (&finalArgs[i])->c_str();
    }
    args[finalArgs.size()] = NULL;

    //DEBUG

    /*for (unsigned long i = 0; i < finalArgs.size(); i++) {
      printf("%s\n", args[i]);
    }*/


    int ret = fork();
    if (ret == 0) {
      execvp(args[0], (char* const*) args);
      perror("Execvp in While");
      exit(1);
    }


    int status;
    waitpid(ret, &status, 0);
    //condition->clear();  // PREVENT MEMEORY LEAK *********

    //printf("%d\n", WIFEXITED(status));
    if (WIFEXITED(status)) {
      int x = WEXITSTATUS(status);
      return x;
    }
    return 1;

  /*SimpleCommand * s = condition->_simpleCommands[0];
  if (*(s->_arguments[0]) != "test") {
    std::string * test = new std::string("test");
    s->_arguments.insert(s->_arguments.begin(), test);
  }
  condition->execute();
  return 0;*/
}

void 
WhileCommand::insertCondition( SimpleCommand * condition ) {
    _condition = condition;
}

void 
WhileCommand::insertListCommands( ListCommands * listCommands) {
    _listCommands = listCommands;
}

void 
WhileCommand::clear() {
  delete _condition;
}

void
WhileCommand::print() {
    printf("IF [ \n"); 
    this->_condition->print();
    printf("   ]; then\n");
    this->_listCommands->print();
}
  
void 
WhileCommand::execute() {
    int x = runTest(this->_condition);
    while(x == 0) {
       //printf("Inside loop\n");
       //print();
       //this->_listCommands->print();
      _listCommands->execute();
      x = runTest(this->_condition);
    }
    //clear();
}
