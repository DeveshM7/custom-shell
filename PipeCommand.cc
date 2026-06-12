/*
 * PipeCommand.cc
 *
 * Executes a pipeline of commands: forks a child per stage, wires the
 * stages together with pipes, applies input/output/error redirection,
 * and handles built-ins and background execution.
 */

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

#include "PipeCommand.hh"
#include "Shell.hh"

extern int yylex_destroy();

// The environment array. Linux declares this via <unistd.h>, but macOS does
// not, so declare it explicitly for portability across both platforms.
extern char **environ;

// Global variable for storing exit value of last command
int lastExitStatus = 0;
int lastBGPID = 0;
std::string lastArgStore = "";
extern std::string shellAbsolutePath;


PipeCommand::PipeCommand() {
    // Initialize a new vector of Simple PipeCommands
    _simpleCommands = std::vector<SimpleCommand *>();

    _outFile = NULL;
    _inFile = NULL;
    _errFile = NULL;
    _background = false;
    _appendOut = false;
    _outCount = 0;
    _clear = true;
}

void PipeCommand::insertSimpleCommand( SimpleCommand * simplePipeCommand ) {
    // add the simple command to the vector
    _simpleCommands.push_back(simplePipeCommand);
}

void PipeCommand::clear() {
    // deallocate all the simple commands in the command vector
    for (auto simplePipeCommand : _simpleCommands) {
        delete simplePipeCommand;
    }

    // remove all references to the simple commands we've deallocated
    // (basically just sets the size to 0)
    _simpleCommands.clear();

    if ( _outFile ) {
        if (_errFile && (_errFile == _outFile)) {
          _errFile = NULL;
        }
        delete _outFile;
    }
    _outFile = NULL;

    if ( _inFile ) {
        delete _inFile;
    }
    _inFile = NULL;

    if ( _errFile ) {
        delete _errFile;
    }
    _errFile = NULL;

    _background = false;
    _appendOut = false;
    _outCount = 0;
}

void PipeCommand::print() {
    printf("\n\n");
    //printf("              COMMAND TABLE                \n");
    printf("\n");
    printf("  #   Simple PipeCommands\n");
    printf("  --- ----------------------------------------------------------\n");

    int i = 0;
    // iterate over the simple commands and print them nicely
    for ( auto & simplePipeCommand : _simpleCommands ) {
        printf("  %-3d ", i++ );
        simplePipeCommand->print();
    }

    printf( "\n\n" );
    printf( "  Output       Input        Error        Background\n" );
    printf( "  ------------ ------------ ------------ ------------\n" );
    printf( "  %-12s %-12s %-12s %-12s\n",
            _outFile?_outFile->c_str():"default",
            _inFile?_inFile->c_str():"default",
            _errFile?_errFile->c_str():"default",
            _background?"YES":"NO");
    printf( "\n\n" );
}

void PipeCommand::execute() {
    // Initialize before every command *** POTENTIALLY PROBLEMATIC ***
    // lastExitStatus = 0;
    // Don't do anything if there are no simple commands

    if ( _simpleCommands.size() == 0 ) {
        Shell::TheShell->prompt();
        return;
    }

    // Print contents of PipeCommand data structure
    // print();

    // Add execution here
    // For every simple command fork a new process
    // Setup i/o redirection
    // and call exec

    // Multiple Redirect case
    if (_outCount > 1) {
      fprintf(stderr, "Ambiguous output redirect.\n");
    }
    else {

    //save in/out
    int tmpin = dup(0);
    int tmpout = dup(1);
    int tmperr = dup(2);

    //set the initial input
    int fdin;
    if (_inFile) {
        const char * infile = _inFile->c_str();
        fdin = open(infile, O_CREAT | O_RDONLY, 
                    S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH);
    }
    else {
        // Use default input
        fdin = dup(tmpin);
    }
    int ret;
    int fdout;
    int fderr;
    int numsimplecommands = _simpleCommands.size();
    for (int i = 0; i < numsimplecommands; i++) {
        bool built_in = false;
        //redirect input
        dup2(fdin, 0);
        close(fdin);
        //setup output
        if (i == numsimplecommands - 1){
            // Last simple command
            if (_outFile){
                const char * outfile = _outFile->c_str();
                if (_appendOut) {
                    fdout = open(outfile, O_CREAT | O_WRONLY | O_APPEND, 0664);
                }
                else {
                    fdout = open(outfile, O_CREAT | O_WRONLY | O_TRUNC, 0664);
                }
            }
            else {
                // Use default output
                fdout = dup(tmpout);
            }

            if (_errFile) {
                const char * errfile = _errFile->c_str();
                if (_appendOut) {
                  fderr = open(errfile, O_CREAT | O_WRONLY | O_APPEND, 0664);
                }
                else {
                  fderr = open(errfile, O_CREAT | O_WRONLY | O_TRUNC, 0644);
                }
            }
            else {
                fderr = dup(tmperr);
            }
        }
        else {
            // Not last
            // simple command
            // create pipe
            int fdpipe[2];
            pipe(fdpipe);
            fdout = fdpipe[1];
            fdin = fdpipe[0];
        } // if/else
        // Redirect output
        dup2(fdout, 1);
        close(fdout);

        // Redirect Errors
        dup2(fderr, 2);
        close(fderr);

        // Convert c++ strings to char * for passing as arguments to execvp
        SimpleCommand * s = _simpleCommands[i];

        // REMOVABLE
        std::vector<std::string> finalArgs = expandEnvVarsAndWildcards(s);
        const char ** args = (const char **)malloc((finalArgs.size() + 1) * sizeof(char*));

        for (size_t i = 0; i < finalArgs.size(); i++) {
          args[i] = (&finalArgs[i])->c_str();
        }
        args[finalArgs.size()] = NULL;


        //const char ** args = expandEnvVarsAndWildcards(s);

        // exit condition
        if (!strcmp(args[0], "exit")) {
            fprintf(stdout, "Good bye!\n");
            dup2(tmpin, 0);
            dup2(tmpout, 1);
            dup2(tmperr, 2);
            close(tmpin);
            close(tmpout);
            close(tmperr);
            yylex_destroy();
            clear();
            exit(1);
        }

        // setenv
        if (!strcmp(args[0], "setenv")) {
           //fprintf(stdout, "setenv found\n");
           if (s->_arguments.size() >= 3) {
              if (setenv(args[1], args[2], 1) != 0) {
                perror("setenv failed");
              }
           }
           else {
              fprintf(stderr, "Usage: setenv VAR VALUE\n");
           }
           built_in = true;
        }

        // unsetenv
        if (!strcmp(args[0], "unsetenv")) {
           if (s->_arguments.size() == 2) {
              if (unsetenv(args[1]) != 0) {
                perror("unsetenv failed");
              }
           }
           else {
              fprintf(stderr, "Usage: unsetenv VAR\n");
           }
           built_in = true;
        }

        // cd
        if (!strcmp(args[0], "cd")) {
          if (s->_arguments.size() == 2) {
            if (chdir(args[1]) != 0) {
              fprintf(stderr, "cd: can't cd to %s", args[1]);
            }
          }
          else {
            const char* homeDirectory = getenv("HOME");
            //fprintf(stdout, "%s\n", homeDirectory);
            if (chdir(homeDirectory) != 0) {
              perror("cd to home failed");
            }
          }
          built_in = true;
        }


        if (!built_in) {
          ret = fork();
          if (ret == 0) {
              // Implement printenv
              if (!strcmp(args[0], "printenv")) {
                  char ** p = environ;
                  while (*p != NULL) {
                      printf("%s\n", *p);
                      p++;
                  }
                  exit(0);
              }

              if (execvp(args[0], (char* const*)args) == -1) {
                fprintf(stderr, "execvp failed inside Pipecommand\n");
                exit(1);

              }
              // perror("execvp");
              free((void*)args);
          }
        }
        lastArgStore = args[s->_arguments.size() - 1];
        free((void*)args);

    } // for


    //restore in/out defaults
    dup2(tmpin, 0);
    dup2(tmpout, 1);
    dup2(tmperr, 2);
    close(tmpin);
    close(tmpout);
    close(tmperr);


    if (!_background) {
        // Wait for last command
        int status;
        waitpid(ret, &status, 0);
        // Save the exit value of the last command
        if (WIFEXITED(status)) {
            lastExitStatus = WEXITSTATUS(status);
            if (lastExitStatus != 0) {
              const char * errorMsg = getenv("ON_ERROR");
              if (errorMsg) {
                printf("%s\n", errorMsg);
              }
            }
        }
    }
    else {
        lastBGPID = ret;
    }
    }

 // execute

    // Clear to prepare for next command
    if (_clear) {
      //clear();
    }

    // Print new prompt
    //Shell::TheShell->prompt();
}

// Expands environment vars and wildcards of a SimpleCommand and
// returns the arguments to pass to execvp.
std::vector<std::string> 
PipeCommand::expandEnvVarsAndWildcards(SimpleCommand * s)
{
    //const char ** args = (const char **) malloc((s->_arguments.size() + 1) * sizeof (char*));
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



            // $ PID check
            if (varName == "$") {
              varValue = std::to_string(getpid());
              special_case = true;
            }

            // ? check
            if (varName == "?") {
              varValue = std::to_string(lastExitStatus);
              special_case = true;
            }

            // ! check
            if (varName == "!") {
              varValue = std::to_string(lastBGPID);
              special_case = true;
            }

            // _ check
            if (varName == "_") {
              varValue = lastArgStore;
              special_case = true;
            }

            // SHELL check
            if (varName == "SHELL") {
              varValue = shellAbsolutePath;
              special_case = true;
            }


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

    // Subshell implementation

    std::vector<std::string> subArgs;

    for (unsigned long i = 0; i < finalArgs.size(); i++) {
      std::string str = finalArgs[i];

      if (!str.empty() && str.front() == '`' && str.back() == '`') {
        std::string subCommand = str.substr(1, str.length() - 2); // Remove the backtick
        std::string output = executeSubshell(subCommand);

        // Split the output by whitespace and add each part as a separate argument
        std::istringstream iss(output);
        std::string token;
        while (iss >> token) {
          subArgs.push_back(token);
        }
      } else {
        subArgs.push_back(str);
      }
    }

    finalArgs = subArgs;

    // Wildcarding Implementation

    std::vector<std::string> finalwcArgs;

    for (unsigned long i = 0; i < finalArgs.size(); i++) {
      size_t found = (finalArgs[i]).find_first_of("*?");
      if (found != std::string::npos) {

        std::vector<std::string> wcArgs;
        expandWildcardsIfNecessary(&finalArgs[i], wcArgs);

        //std::cout << wcArgs.size() << std::endl;

        // Sort the arguments received from the wc expansion

        if (wcArgs.size() == 0) {
          finalwcArgs.push_back(finalArgs[i]);
          continue;
        }
        std::sort(wcArgs.begin(), wcArgs.end());
        for (unsigned long j = 0; j < wcArgs.size(); j++) {
          //std::cout << wcArgs[j] << std::endl;
          finalwcArgs.push_back(wcArgs[j]);
        }

      } else {
        finalwcArgs.push_back(finalArgs[i]);
      }
    }

    finalArgs = finalwcArgs;


    return finalArgs;
}

std::string PipeCommand::executeSubshell(std::string subCommand) {
  subCommand += "\nexit\n";
  int pin[2], pout[2];
  pipe(pin); pipe(pout);


  int ret;
  ret = fork();
  if (ret == 0) {
    // Redirect input
    dup2(pin[0], 0);
    close(pin[0]);

    // Redirect output
    dup2(pout[1], 1);
    close(pout[1]);

    // Close pipes child does not need
    close(pin[1]);
    close(pout[0]);

    const char** args = (const char **) malloc(2 * sizeof(char*));
    args[0] = "/proc/self/exe";
    args[1] = NULL;
    if (execvp(args[0], (char* const*)args) == -1) {
      fprintf(stderr, "execvp failed inside shell.l\n");
      exit(1);
    }
    //perror("execvp");

    // Child should automatically close pin[0] and pout[1]

  }
      // Send the subshell command to child and close pipe
      write(pin[1], subCommand.c_str(), subCommand.size());
      close(pin[1]);

      // Close pipes parent does not need
      close(pin[0]);
      close(pout[1]);

      std::string output;
      char buffer[1024];
      ssize_t count;
      while ((count = read(pout[0], buffer, sizeof(buffer))) > 0) {
        output.append(buffer, count);
      }

      output = output.substr(0, output.length() - 11);

      close(pout[0]);

      waitpid(ret, NULL, 0);

      // Remove newlines
      for (auto it = output.rbegin(); it != output.rend(); ++it) {
        if (*it == '\n') {
          *it = '\t';
        }
      }
      return output;
}

void PipeCommand::expandWildcardsIfNecessary(std::string * arg, std::vector<std::string>& wcArgs) {
  char * arg_c = (char *)arg->c_str();

  // Absolute paths
  if (arg_c[0] == '/') {
    expandWildcard("", std::string(arg_c), wcArgs);
    return;
  }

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
    return;
  }

  DIR * dir = opendir(".");
  if (dir == NULL) {
    perror("opendir");
    return;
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
  //std::sort(entriesArray.begin(), entriesArray.end());

  for (unsigned long i = 0; i < entriesArray.size(); i++) {
    wcArgs.push_back(entriesArray[i]);
  }

  closedir(dir);
  regfree(&re);
  free(reg);
}

void PipeCommand::expandWildcard(std::string prefix, std::string suffix, std::vector<std::string>& wcArgs) {
  if (suffix.empty()) {
    wcArgs.push_back(prefix);
    return;
  }

  std::string fullPrefix = "";
  if (prefix.empty()) {
    if (suffix[0] == '/') {
      suffix = suffix.substr(1);
      fullPrefix = prefix + "/";
    }
    else {
      fullPrefix = prefix;
    }
  }
  else {
    fullPrefix = prefix + "/";
  }

  size_t s = suffix.find('/');
  std::string component;
  if (s != std::string::npos) {
    component = suffix.substr(0, s);
    suffix = suffix.substr(s + 1);
  } else {
    component = suffix;
    suffix.clear(); // ******
  }

  std::string newPrefix;
  if (component.find_first_of("*?") == std::string::npos) {
    newPrefix = fullPrefix.empty() ? component : prefix + "/" + component;
    expandWildcard(newPrefix, suffix, wcArgs);
    return;
  }

  char * arg_c = (char *)component.c_str();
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
    return;
  }


  std::string dir = fullPrefix.empty() ? "." : fullPrefix;
  DIR * d = opendir(dir.c_str());
  if (d == nullptr) return;

  struct dirent * ent;

  while ((ent = readdir(d)) != NULL) {
    if (regexec(&re, ent->d_name, 1, NULL, 0) == 0) {
      if (ent->d_name[0] == '.'){
        if (arg_c[0] == '.') {
          newPrefix = fullPrefix.empty() ? ent->d_name : prefix + "/" + ent->d_name;
          expandWildcard(newPrefix, suffix, wcArgs);
          //entriesArray.push_back(std::string(ent->d_name));
          }
      } else {
        newPrefix = fullPrefix.empty() ? ent->d_name : prefix + "/" + ent->d_name;
        expandWildcard(newPrefix, suffix, wcArgs);
        //entriesArray.push_back(std::string(ent->d_name));
      }
    }
  }

  closedir(d);
  regfree(&re);
  free(reg);
}
