
/*
 * CS-252
 * shell.y: parser for shell
 *
 * This parser compiles the following grammar:
 *
 *	cmd [arg]* [> filename]
 *
 * you must extend it to understand the complete shell grammar
 *
 */

%code requires 
{
#include <string>

#if __cplusplus > 199711L
#define register      // Deprecated in C++11 so remove the keyword
#endif
}

%union
{
  char        *string_val;
  // Example of using a c++ type in yacc
  std::string *cpp_string;
}

%token <cpp_string> WORD
%token NOTOKEN GREAT GREATGREAT GREATAMPERSAND GREATGREATAMPERSAND 
%token AMPERSAND PIPE LESS NEWLINE IF FI THEN LBRACKET RBRACKET SEMI
%token DO DONE WHILE FOR IN TWOAMPERSAND

%{
//#define yylex yylex
#include <cstdio>
#include "Shell.hh"
#include <stack>

std::stack<ListCommands *> stackListCommands;
std::stack<WhileCommand *> stackWhileCommands;
std::stack<ForCommand *> stackForCommands;

void yyerror(const char * s);
int yylex();
//bool whileLoop = false; //REMOVE

%}


%%

goal: command_list;

arg_list:
        arg_list WORD {
          Shell::TheShell->_simpleCommand->insertArgument( $2 ); }
        | /*empty string*/
 ;

cmd_and_args:
    WORD {
          //Shell::TheShell->_simpleCommand = new SimpleCommand(); 
          Shell::TheShell->_simpleCommand->insertArgument( $1 );
        }
        arg_list
  ;

pipe_list:
        cmd_and_args
      {
    Shell::TheShell->_pipeCommand->insertSimpleCommand(
        Shell::TheShell->_simpleCommand );
    Shell::TheShell->_simpleCommand = new SimpleCommand(); // Why?
      }
   | pipe_list PIPE cmd_and_args
      {
      Shell::TheShell->_pipeCommand->insertSimpleCommand(
        Shell::TheShell->_simpleCommand );
      Shell::TheShell->_simpleCommand = new SimpleCommand(); // Why?
      }
  ;

io_modifier:
     GREATGREAT WORD
     {
    Shell::TheShell->_pipeCommand->_outFile = $2;
    Shell::TheShell->_pipeCommand->_appendOut = true;
     }
   | GREAT WORD
      {
    Shell::TheShell->_pipeCommand->_outFile = $2;
    Shell::TheShell->_pipeCommand->_outCount += 1;
      }
   | GREATGREATAMPERSAND WORD
      {
    Shell::TheShell->_pipeCommand->_outFile = $2;
    Shell::TheShell->_pipeCommand->_errFile = $2;
    Shell::TheShell->_pipeCommand->_appendOut = true;
      }
   | GREATAMPERSAND WORD
      {
    Shell::TheShell->_pipeCommand->_outFile = $2;
    Shell::TheShell->_pipeCommand->_errFile = $2;
      }
   | LESS WORD
      {
    Shell::TheShell->_pipeCommand->_inFile = $2;
      }
   | TWOAMPERSAND WORD
      {
    Shell::TheShell->_pipeCommand->_errFile = $2;
      }
  ;

io_modifier_list:
  io_modifier_list io_modifier
  | /*empty*/
  ;

background_optional:
  AMPERSAND
    {
  Shell::TheShell->_pipeCommand->_background = true;
    }
  | /*empty*/
  ;

SEPARATOR:
  NEWLINE
  | SEMI
  ;

command_line:
   pipe_list io_modifier_list background_optional SEPARATOR
         {
      Shell::TheShell->_listCommands->
    insertCommand(Shell::TheShell->_pipeCommand);
      Shell::TheShell->_pipeCommand = new PipeCommand();
         }
        | if_command SEPARATOR 
         {
      Shell::TheShell->_listCommands->
    insertCommand(Shell::TheShell->_ifCommand);
         }
        | while_command SEPARATOR 
        {
          Shell::TheShell->_listCommands->insertCommand(stackWhileCommands.top());
          stackWhileCommands.pop();
        }
        | for_command SEPARATOR 
        {
          Shell::TheShell->_listCommands->insertCommand(stackForCommands.top());
          stackForCommands.pop();
          //printf("for\n"); 
        }
        | SEPARATOR /*accept empty cmd line*/
        | error SEPARATOR {yyerrok; Shell::TheShell->clear(); }
  ;          /*error recovery*/

command_list :
     command_line
  {
     Shell::TheShell->execute();
  }
     |
     command_list command_line 
  {
      Shell::TheShell->execute();
  }
     ;  /* command loop*/

if_command:
    IF LBRACKET
  {
      Shell::TheShell->_level++;
      Shell::TheShell->_ifCommand = new IfCommand();
  }
    arg_list RBRACKET SEMI THEN
  {
      Shell::TheShell->_ifCommand->insertCondition(
        Shell::TheShell->_simpleCommand);
      Shell::TheShell->_simpleCommand = new SimpleCommand();
  }
    command_list FI 
  {
      Shell::TheShell->_level--;
      Shell::TheShell->_ifCommand->insertListCommands(
        Shell::TheShell->_listCommands);
      Shell::TheShell->_listCommands = new ListCommands();
  }
    ;

while_command:
    WHILE LBRACKET 
    {
      Shell::TheShell->_level++;
      Shell::TheShell->_whileCommand = new WhileCommand();
      stackWhileCommands.push(Shell::TheShell->_whileCommand); // Push while Command on the stack
      Shell::TheShell->_listCommands = new ListCommands();
      stackListCommands.push(Shell::TheShell->_listCommands); // Push list Commands on the stack

    }
    arg_list RBRACKET SEMI DO 
    {
      //Shell::TheShell->_pipeCommand->_clear = false;
      Shell::TheShell->_whileCommand->insertCondition(
        Shell::TheShell->_simpleCommand);
      Shell::TheShell->_simpleCommand = new SimpleCommand();
      //whileLoop = true; // REMOVE
    }
    command_list DONE 
    {
      Shell::TheShell->_level--;

      Shell::TheShell->_whileCommand = stackWhileCommands.top();
      Shell::TheShell->_whileCommand->insertListCommands(
        Shell::TheShell->_listCommands);
      stackListCommands.pop();
      //Shell::TheShell->_listCommands = new ListCommands();
      if (stackListCommands.empty()) {
        Shell::TheShell->_listCommands = new ListCommands();
      } else {
        Shell::TheShell->_listCommands = stackListCommands.top();
      }
      //stackListCommands.pop();

    }
    ;

for_command:
    FOR WORD IN
    {
      Shell::TheShell->_level++;
      Shell::TheShell->_forCommand = new ForCommand();
      stackForCommands.push(Shell::TheShell->_forCommand); // Push For Command on the stack
      Shell::TheShell->_listCommands = new ListCommands();
      stackListCommands.push(Shell::TheShell->_listCommands); // Push list Commands on the stack

      Shell::TheShell->_simpleCommand->insertArgument( $2 );
    }
    arg_list SEMI DO
    {
      Shell::TheShell->_forCommand->insertCondition(
        Shell::TheShell->_simpleCommand);
      Shell::TheShell->_simpleCommand = new SimpleCommand();
    }
    command_list DONE
    {
      Shell::TheShell->_level--;

      Shell::TheShell->_forCommand = stackForCommands.top();
      Shell::TheShell->_forCommand->insertListCommands(
        Shell::TheShell->_listCommands);
      stackListCommands.pop();

      if (stackListCommands.empty()) {
        Shell::TheShell->_listCommands = new ListCommands();
      } else {
        Shell::TheShell->_listCommands = stackListCommands.top();
      }

      //Shell::TheShell->_listCommands = new ListCommands();
    }
    ;

%%

void
yyerror(const char * s)
{
  fprintf(stderr,"%s", s);
}

#if 0
main()
{
  yyparse();
}
#endif
