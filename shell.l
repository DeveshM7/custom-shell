
/*
 *
 * CS-252 
 * shell.l: lexical analyzer for shell
 * You have to extend it.
 *
 */

%{

#include <cstring>
#include "y.tab.hh"
#include "Shell.hh"
#include <string>
#include <sys/wait.h>
#include <iostream>
#include <unistd.h>
#include <stdio.h>

static  void yyunput (int c,char *buf_ptr  );

void myunputc(int c) {
  unput(c);
}

%}

%option noyywrap

%x SRC_FILENAME

%%

"#".*\n {
  /* Discard comments starting with # */
}


\n {
  return NEWLINE;
}

[ \t] {
  /* Discard spaces and tabs */
}

">" {
  return GREAT;
}

"<" {
  return LESS;
}

"|" {
  return PIPE;
}

">>" {
  return GREATGREAT;
}

">&" {
  return GREATAMPERSAND;
}

">>&" {
  return GREATGREATAMPERSAND;
}

"2>" {
  return TWOAMPERSAND;
}

"&" {
  return AMPERSAND;
}

"[" {
  return LBRACKET;
}

"]" {
  return RBRACKET;
}

"if" {
  return IF;
}

"then" {
  return THEN;
}

"fi" {
  return FI;
}

"while" {
  return WHILE;
}

"do" {
  return DO;
}

"done" {
  return DONE;
}

"for" {
  return FOR;
}

"in" {
  return IN;
}

";" {
  return SEMI;
}


\`[^\n\`]*\`|$\([^\n]*\) {
  // Only give the string in the form `.....`
  std::string token;
  if (yytext[0] == '`') { // In case of ``, do nothing
    token = std::string(yytext);
  }
  else { // In case of $(...), remove them and add ``
    token = std::string("`") + std::string(yytext + 2, yyleng - 3) + std::string("`");
  }
  yylval.cpp_string = new std::string(token);
  return WORD;
}

"source " {
  // Transition to a state to capture the filename next
  BEGIN(SRC_FILENAME);
}

<SRC_FILENAME>[^ \t\n]+ {
  FILE *in = fopen(yytext, "r+");
  if (!in) {
    perror("fopen");
    // If we fail to open the file, return to the INITIAL state
    BEGIN(INITIAL);
  } else {
    //fputc('\n',in);
    // Create a new buffer for the file and switch to it
    YY_BUFFER_STATE newBuf = yy_create_buffer(in, YY_BUF_SIZE);
    yypush_buffer_state(newBuf);

    BEGIN(INITIAL);

    //Shell::TheShell->_enablePrompt = false;

    // Parse the file
    yyparse();

    yypop_buffer_state();
    //yy_delete_buffer(newBuf);

    fclose(in);
    //BEGIN(INITIAL);

    //Shell::TheShell->_enablePrompt = true;
  }
}


~[^ \n\t]* {
  std::string str = std::string(yytext);
  std::string home = getenv("HOME");
  if (str.size() == 1) {
    yylval.cpp_string = new std::string(home);
  } 
  else {
    if (str[1] == '/') {
      str = home + str.substr(1, -1);
    } 
    else {
      str = std::string("/homes/") + str.substr(1,-1);
    }
    yylval.cpp_string = new std::string(str);
  }
  return WORD;
}




\"([^"\\]|\\.)*\" {
  yylval.cpp_string = new std::string(yytext + 1, yyleng - 2);
  return WORD;
}


([^ \t\n;><|\\]|\\.)+ {

  std::string token;
  for(int i = 0; yytext[i] != '\0'; ++i) {
    if(yytext[i] == '\\' && yytext[i+1] != '\0') {
      token += yytext[++i];
    } else {
      token += yytext[i];
    }
  }
  yylval.cpp_string = new std::string(token);
  return WORD;
}
