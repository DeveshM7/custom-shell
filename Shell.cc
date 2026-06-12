
#include <unistd.h>
#include <cstdio>
#include <signal.h>
#include <sys/wait.h>
#include <iostream>

#include "Command.hh"
#include "Shell.hh"

// Global Source Check
bool source = false;

int yyparse(void);
extern int yylex_destroy();
void yyrestart(FILE * file);

Shell * Shell::TheShell;


Shell::Shell() {
    //this->lastExitStatus = 0; // REMOVABLE
    this->_level = 0;
    this->_enablePrompt = true;
    this->_listCommands = new ListCommands(); 
    this->_simpleCommand = new SimpleCommand();
    this->_pipeCommand = new PipeCommand();
    this->_currentCommand = this->_pipeCommand;
    //this->_whileCommand = new WhileCommand(); // REMOVE
    if ( !isatty(0)) {
        this->_enablePrompt = false;
    }
}

void Shell::prompt() {
    if (_enablePrompt) {
     //fflush(NULL);
      const char * customPrompt = getenv("PROMPT");
      if (customPrompt) {
        printf("%s>", customPrompt);
      } else {
        printf("myshell>");
      }
      fflush(stdout);
    }
}

void Shell::print() {
    printf("\n--------------- Command Table ---------------\n");
    this->_listCommands->print();
}

void Shell::clear() {
    this->_listCommands->clear();
    this->_simpleCommand->clear();
    this->_pipeCommand->clear();
    this->_currentCommand->clear();
    this->_level = 0;
    //this->lastExitStatus = 0; // REMOVABLE
}

void Shell::execute() {
  if (this->_level == 0 ) {
    //this->print();
    this->_listCommands->execute();
    this->_listCommands->clear();
    //if (source) {
     // source = false;
    //} else {
      this->prompt();
   // }
  }
}

void yyset_in (FILE *  in_str );


extern "C" void sigChldHandler(int sig)
{   int wstatus;
    while (waitpid(-1, &wstatus, WNOHANG) != -1);
}


extern "C" void sigIntHandler(int sig)
{
    fprintf(stdout, "\n");
    if (Shell::TheShell->_listCommands->_commands.size() == 0) {
        Shell::TheShell->prompt();
    }
}

std::string shellAbsolutePath;

int 
main(int argc, char **argv) {


  char *resolvedPath = realpath(argv[0], NULL);
  shellAbsolutePath = std::string(resolvedPath);
  free(resolvedPath); // Free the memory allocated by realpath

  Shell::TheShell = new Shell();


  FILE * fd = fopen(".shellrc", "r");
  bool shellrc = false;
  if (fd) {
    yyrestart(fd);
    Shell::TheShell->_enablePrompt = false;
    yyparse();
    Shell::TheShell->_enablePrompt = true;
    yyrestart(stdin);
    fclose(fd);
    shellrc = true;
  }


  char * input_file = NULL;

  if (!shellrc) {
    if ( argc > 1 ) {
      input_file = argv[1];
      FILE * f = fopen(input_file, "r");
      if (f==NULL) {
          fprintf(stderr, "Cannot open file %s\n", input_file);
          perror("fopen");
          exit(1);
      }
      yyset_in(f);
    }
  }

  if (input_file != NULL) {
      // No prompt if running a script
    Shell::TheShell->_enablePrompt = false;
  }
  else {
    Shell::TheShell->prompt();
  }


  setenv("#", std::to_string(argc - 2).c_str(), 1);

  for (int i = 1; i < argc; i++) {
    setenv(std::to_string(i - 1).c_str(), argv[i], 1);
  }

  // sigIntHandler
  struct sigaction sa;
  sa.sa_handler = sigIntHandler;
  sigemptyset(&sa.sa_mask);
  sa.sa_flags = SA_RESTART;


  if(sigaction(SIGINT, &sa, NULL)) {
      perror("sigaction");
      exit(-1);
  }

  // sigChldHandler
  struct sigaction sa_chld;
  sa_chld.sa_handler = sigChldHandler;
  sigemptyset(&sa_chld.sa_mask);
  sa_chld.sa_flags = SA_RESTART;

  if (sigaction(SIGCHLD, &sa_chld, NULL)) {
      perror("sigaction SIGCHLD");
      exit(-1);
  }


  yyparse();
  //yylex_destroy();
  delete(Shell::TheShell);
}


