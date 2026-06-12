#include <stdio.h>
#include <unistd.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/wait.h>

#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <cstring>
#include <string>
#include <sstream>
#include <vector>
#include <regex.h>
#include <dirent.h>
#include <algorithm>
#include <cctype>

#include "Command.hh"
#include "SimpleCommand.hh"
#include "ForCommand.hh"

ForCommand::ForCommand() {
    _condition = NULL;
    _listCommands =  NULL;
}


// Run condition with command "test" and return the exit value.
int
ForCommand::runTest(SimpleCommand * condition) {
    // Insert test as a new argument in
    /*if (*(condition->_arguments[0]) != "test") {
      std::string * test = new std::string("test");
      condition->_arguments.insert(condition->_arguments.begin(), test);
    }*/
    //SimpleCommand * s = condition;

    // DEBUG THE CONDITION ARGS

    /*for (unsigned long i = 0; i < condition->_arguments.size(); i++) {
      //printf("%s\n", *(condition->_arguments[i]));
      std::cout << *(condition->_arguments[i]) << std::endl;
    }*/

    std::vector<std::string *> wcArgs;


    // WILDCARDING ******

    for (unsigned long i = 0; i < condition->_arguments.size(); i++) {

    size_t found = (*(condition->_arguments[i])).find_first_of("*?");
    if (found != std::string::npos) {

    char * arg_c = (char *)condition->_arguments[i]->c_str();


    char * reg = (char *)malloc(2 * strlen(arg_c) + 10);
    char * a = arg_c;
    char * r = reg;

    *r = '^'; r++;
    while (*a) {
      if(*a == '*') { *r='.'; r++; *r='*'; r++;}
      else if (*a == '?') { *r='.'; r++;}
      else if (*a == '.') { *r='\\'; r++; *r='.'; r++;}
      else { *r=*a; r++;}
      a++;
    }
    *r='$'; r++; *r=0;

  //printf("regex: %s\n", reg);

    regex_t re;

    int expbuf = regcomp(&re, reg, REG_EXTENDED|REG_NOSUB);
    if (expbuf != 0) {
      perror("regcomp");
      return 0;
    }

    DIR * dir = opendir(".");
    if (dir == NULL) {
      perror("opendir");
      return 0;
    }

    struct dirent * ent;

    std::vector<std::string> entriesArray;

    while ((ent = readdir(dir)) != NULL) {
      if (regexec(&re, ent->d_name, 1, NULL, 0) == 0) {
        if (ent->d_name[0] == '.'){
          if (arg_c[0] == '.') {
            entriesArray.push_back(std::string(ent->d_name));
          }
        } else {
          entriesArray.push_back(std::string(ent->d_name));
        }
      }
    }

    // Sort array
    std::sort(entriesArray.begin(), entriesArray.end());

    for (unsigned long i = 0; i < entriesArray.size(); i++) {
      wcArgs.push_back(new std::string(entriesArray[i]));
    }

    closedir(dir);
    regfree(&re);

    } // if end
    else {
      wcArgs.push_back(condition->_arguments[i]);
    }
    } // for end

    // WILDCARDING *********

    condition->_arguments = wcArgs;

    return 0;


}

void 
ForCommand::insertCondition( SimpleCommand * condition ) {
    _condition = condition;
}

void 
ForCommand::insertListCommands( ListCommands * listCommands) {
    _listCommands = listCommands;
}

void 
ForCommand::clear() {
  delete _condition;
}

void
ForCommand::print() {
    printf("IF [ \n"); 
    this->_condition->print();
    printf("   ]; then\n");
    this->_listCommands->print();
}
  
void 
ForCommand::execute() {
    runTest(this->_condition);

    for (unsigned long i = 0; i < _condition->_arguments.size() - 1; i++) {
      //runtest(this->_condition);
      setenv(_condition->_arguments[0]->c_str(),_condition->_arguments[i + 1]->c_str(), 1);

      _listCommands->execute();
    }
    //clear();
}
