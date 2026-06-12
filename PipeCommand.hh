#ifndef pipecommand_hh
#define pipecommand_hh

#include "Command.hh"
#include "SimpleCommand.hh"

// Command Data Structure

class PipeCommand : public Command {
public:
  std::vector<SimpleCommand *> _simpleCommands;
  std::string * _outFile;
  std::string * _inFile;
  std::string * _errFile;
  bool _background;
  bool _appendOut;
  bool _clear;
  int _outCount;


  PipeCommand();
  void insertSimpleCommand( SimpleCommand * simpleCommand );

  void clear();
  void print();
  void execute();

  // Expands environment vars and wildcards of a SimpleCommand and
  // returns the arguments to pass to execvp.
  std::vector<std::string> expandEnvVarsAndWildcards(SimpleCommand * simpleCommandNumber);

  //Subshell execution
  std::string executeSubshell(std::string subCommand);

  // Wildcard Implementation
  void expandWildcardsIfNecessary(std::string * arg, std::vector<std::string>& wcArgs);
  void expandWildcard(std::string prefix, std::string suffix, std::vector<std::string>& wcArgs);


};

#endif
