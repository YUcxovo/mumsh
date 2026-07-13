# mumshell

`mumsh`, is a small Unix-like shell written in C that supports essential shell features including command execution, I/O redirection, pipelines, and background jobs.

## Features

- External commands and built-in commands such as `pwd`, `cd`, `exit`, and `jobs`
- Input, output, and append redirection with `<`, `>`, and `>>`
- Pipelines and background jobs
- Single and double quotes, including incomplete multiline input
- Signal handling for Ctrl-C and Ctrl-D
- Basic line editing with cursor movement, insertion, Backspace, and Delete
- Shell-style syntax and error reporting

## Build and Run

Requirements are a C17 compiler, Python 3 for local tests, and a Linux environment. Clang is required for the sanitizer targets, especially MSan.

```bash
make
make test
make asan
make ubsan
make msan
make qa
./mumsh
```

The default build uses `CC` (`cc` by default), while sanitizer targets use `CLANG` (`clang` by default). Both can be overridden from the command line.

## Architecture

The REPL reads input through the line editor, then passes it through lexing, syntax validation, parsing, and execution. The executor handles built-ins, pipelines, redirection, and background job tracking.

```mermaid
flowchart LR
    A[REPL] --> B[Line editor]
    B --> C[Lexer]
    C --> D[Syntax validation]
    D --> E[Parser]
    E --> F[Executor]
    F --> G[Built-ins]
    F --> H[Processes and pipelines]
    F --> I[Job manager]
```

## Project Structure

- `src/`: shell implementation
- `include/`: module headers
- `tests/`: local regression tests
- `Makefile`: build, analysis, sanitizer, and test targets
