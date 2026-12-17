# Restaurant Delivery Orders: window version

Two programs, one set of classes.

| File | What it is |
| --- | --- |
| `restaurant_orders.cpp` | The console program. Unchanged, byte for byte. |
| `restaurant_gui.cpp` | The window program. Same `Order` and `DeliveryManager` classes, one button per menu choice. |

## Build

MinGW (g++):

```
g++ -std=c++17 -O2 -mwindows -static -o restaurant_gui.exe restaurant_gui.cpp
g++ -std=c++17 -O2 -static -o restaurant_orders.exe restaurant_orders.cpp
```

`-mwindows` sets the Windows GUI subsystem, so no black console window opens behind the window.
`-static` puts the C++ runtime inside the .exe, so it runs on a machine that does not have the MinGW DLLs on its PATH.

Visual Studio (x64 Native Tools Command Prompt):

```
cl /std:c++17 /EHsc /utf-8 /O2 restaurant_gui.cpp /link /SUBSYSTEM:WINDOWS /OUT:restaurant_gui.exe
cl /std:c++17 /EHsc /utf-8 /O2 restaurant_orders.cpp /link /OUT:restaurant_orders.exe
```

`/SUBSYSTEM:WINDOWS` is the MSVC equivalent of `-mwindows`.
`/utf-8` is there because the console file has Arabic comments written in UTF-8; without it, cl prints warning C4819.

Both commands are run from the folder that holds both .cpp files. The window build produces one .exe; there is nothing else to install.

## How the window works

- One window, titled "Restaurant Delivery Orders - Algorithms Project".
- Thirteen buttons in a column on the left, one for each console menu choice, plus the self test.
- A value box under the buttons, for the number a task asks for: N for random orders, k for the rank questions, the load limit for the delivery run.
- A large read-only text area on the right, showing the result of the last button pressed.

The window file contains no algorithm. It includes `restaurant_orders.cpp` and calls the same `DeliveryManager` methods the menu calls. The console file has its own `main()`, so the window file renames it (`#define main consoleMain`) to avoid a clash with `WinMain`. That renamed function is never called.

The output is the same text the console prints, because it is the same printing code. Each task runs with `cout` and `cin` pointed at strings instead of the screen: the method prints into a string, the string goes into the text area. So the table columns, the prompts (`Enter k (1 = cheapest): `) and the error messages (`k must be between 1 and 20`) all come out identical in both programs.

## Notes

- Button 12 (timing comparison) works for a few seconds. The text area shows "Working..." while it runs, and the window does not repaint until it finishes.
- If a task needs a number and the box is empty or holds something that is not a number, a small message box says so instead of running the task with a bad value. Out-of-range numbers (k = 999, N = 0) are still caught by the checks inside `DeliveryManager`, exactly as in the console.
- The window is not resizable, on purpose: the fixed layout never has to be recalculated.
