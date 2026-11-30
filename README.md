# c-calculator

A very small calculator window, written in plain C with the Win32 API.
All the code is in [main.c](main.c). It has comments on almost every line.

## Build

You need Visual Studio with the "Desktop development with C++" workload.

```
build.bat
```

This creates `calculator.exe`.

## Run

```
calculator.exe
```

## Where to start reading

1. `WinMain` at the bottom: the program starts here.
2. `WindowProc`: handles messages from Windows (button clicks, closing).
3. `HandleButton` and the `Press...` functions: the calculator logic.
