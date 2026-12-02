# PX390 - Scientific Computing

C exercises and workshop work for the PX390 Scientific Computing module.

## Layout

- `coursework/quiz1/` - Quiz 1 solutions
- `coursework/quiz2/` - Quiz 2 solutions
- `coursework/workshops/` - workshop exercises, grouped by workshop
- `coursework/basics/` - introductory C exercises
- `build/` - local build output (ignored by Git)
- `.vscode/` - VS Code build and debugging configuration

## Building

The project uses GCC. From VS Code, open a `.c` file and run the default
**Build** task. The executable is written to `build/`.

To compile a source file manually:

```powershell
gcc coursework\quiz2\quiz2q1.c -o build\quiz2q1.exe
```

Workshop sources that use Intel oneMKL require oneMKL to be installed. On
Windows, install it with `winget install --id Intel.oneMKL --exact`, then use
the **Build with Intel oneMKL** task in VS Code. The task uses the standard
oneAPI installation directory. Add the oneMKL `bin` and compiler `bin`
directories to `PATH` so programs can find the runtime DLLs, then reopen VS
Code or its terminal.

Generated executables are intentionally excluded from version control.
