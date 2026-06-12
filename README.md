# shell

A Unix shell written in C++, with a [Flex](https://github.com/westes/flex) lexer
and [Bison](https://www.gnu.org/software/bison/) parser front-end. It reads
command lines, builds an in-memory model of the requested pipeline, and executes
it using the standard POSIX process primitives (`fork`, `execvp`, `pipe`, `dup2`,
`waitpid`).

It supports pipelines, all common I/O redirections, quoting and escaping,
environment-variable expansion, wildcard and tilde expansion, a set of built-in
commands, subshells, a startup config file, and `if` / `while` / `for` control
flow.

## Features

**Execution**
- Simple command execution via `fork` + `execvp` with `PATH` lookup
- Arbitrary-length pipelines: `a | b | c`
- Background execution with `&`, with the PID of the last background job
  available as `$!`
- Reaping of background/zombie processes via a `SIGCHLD` handler

**Redirection**
- Input: `< file`
- Output: `> file` (truncate) and `>> file` (append)
- Error: `2> file`
- Combined stdout+stderr: `>& file` and `>>& file`
- Multiple redirections on a single command line

**Expansion & quoting**
- Environment variable expansion: `${VAR}`
- Special variables: `$?` (last exit status), `$!` (last background PID),
  `$$` (shell PID), `$_` (last argument of the previous command), `$0`...`$n`
  (positional / shell name)
- Double quotes (`"..."`) and backslash escaping
- Tilde expansion: `~` and `~user`
- Wildcard / glob expansion: `*` and `?`, including across directories

**Built-in commands**
- `cd [dir]` — change directory (with `cd` to home and `cd -` style handling)
- `setenv VAR value` / `unsetenv VAR`
- `printenv`
- `source FILE` — execute a script file in the current shell
- `exit`

**Control flow**
- `if ... then ... [else ...] fi`
- `while ... do ... done`
- `for VAR in LIST do ... done`

**Other**
- Subshells: `$(command)` runs a command and substitutes its output
- A startup file (`.shellrc`) sourced on launch, if present
- A configurable prompt

## Architecture

The shell is split into a parser front-end and a command-object model:

| File | Responsibility |
|------|----------------|
| `shell.l` | Flex lexer — tokenizes the input line (words, operators, quotes, redirections). |
| `shell.y` | Bison grammar — assembles tokens into commands and control-flow structures. |
| `Shell.{cc,hh}` | Shell entry point, REPL loop, signal handlers, prompt, `.shellrc` sourcing. |
| `Command.{cc,hh}` | Base `Command` type. |
| `SimpleCommand.{cc,hh}` | A single program invocation plus its arguments; performs argument expansion (env vars, tilde, wildcards). |
| `PipeCommand.{cc,hh}` | A full pipeline: sets up pipes and redirections, forks each stage, dispatches built-ins, and waits on the pipeline. |
| `ListCommands.{cc,hh}` | A sequence of commands (e.g. the body of a control-flow block). |
| `IfCommand.{cc,hh}` | `if` / `then` / `else` evaluation. |
| `WhileCommand.{cc,hh}` | `while` loop evaluation. |
| `ForCommand.{cc,hh}` | `for ... in` loop evaluation. |

Parsing flow: `shell.l` produces tokens → `shell.y` builds a `PipeCommand`
(optionally nested inside an `If`/`While`/`For` structure) → the command model
expands arguments and executes, wiring file descriptors with `pipe`/`dup2` and
spawning processes with `fork`/`execvp`.

## Build

Requires a C++17 compiler, **Flex**, and **Bison** (≥ 3.0).

```sh
make
```

This generates the lexer/parser, compiles all sources, and produces a `shell`
executable. To clean build artifacts:

```sh
make clean
```

### macOS note

macOS ships an old Bison (2.3) that cannot parse this grammar. Install a modern
one with Homebrew and point `make` at it:

```sh
brew install bison
make YACC="$(brew --prefix bison)/bin/bison -y -d -t --debug"
```

## Usage

Run interactively:

```sh
./shell
```

Or feed it a script on stdin:

```sh
./shell < script.sh
```

### Examples

```sh
# pipelines and redirection
ls -la | grep '\.cc' | wc -l > count.txt

# environment variables
setenv NAME world
echo "hello ${NAME}"

# wildcards and tilde
ls *.hh
ls ~/Projects

# control flow
for f in *.cc do echo $f done

while expr ${i} "<" 3 do echo ${i} done
```

## License

[MIT](LICENSE) © Devesh Maheshwari
