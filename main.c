/*
 * c-calculator - a very small calculator window, written in plain C.
 *
 * It uses the Win32 API. That is the "native" way to make windows on
 * Windows. No extra libraries are needed. Everything is in this one file.
 *
 * How a Win32 program works, in short:
 *   1. We describe a "window class" (what kind of window we want).
 *   2. We create the window and its child controls (the buttons).
 *   3. We run a "message loop". Windows sends us messages, such as
 *      "a button was clicked" or "the window is closing".
 *   4. A function we write (WindowProc) handles each message.
 */

/* ------------------------------------------------------------------ */
/* Includes                                                            */
/* ------------------------------------------------------------------ */

/*
 * #include copies another file into this one before compiling.
 * <angle brackets> mean "a system header", one that comes with the compiler.
 */
#include <windows.h> /* Win32 API: windows, buttons, messages     */
#include <stdio.h>   /* snprintf: writes text into a char array      */
#include <stdlib.h>  /* atof: turns text into a number               */
#include <string.h>  /* strlen, strcmp: work with text (strings)     */

/* ------------------------------------------------------------------ */
/* Constants                                                           */
/* ------------------------------------------------------------------ */

/*
 * #define makes a name for a value. The compiler replaces the name
 * with the value everywhere before compiling. It is not a variable.
 */
#define BUTTON_ID_BASE 100 /* Button IDs start at 100: 100, 101, 102 ... */
#define BUTTON_COUNT   16  /* 4 rows x 4 columns                         */
#define BUTTON_SIZE    60  /* Width and height of one button, in pixels  */
#define MARGIN         10  /* Empty space around things, in pixels       */
#define DISPLAY_HEIGHT 50  /* Height of the number display at the top    */

/*
 * The text on each button, in screen order (left to right, top to bottom).
 *
 * "const char *" means "a pointer to text that we will not change".
 * labels[16] means "an array of 16 of those".
 */
static const char *labels[BUTTON_COUNT] = {
    "7", "8", "9", "/",
    "4", "5", "6", "*",
    "1", "2", "3", "-",
    "C", "0", "=", "+"
};

/* ------------------------------------------------------------------ */
/* Global state                                                        */
/* ------------------------------------------------------------------ */

/*
 * "static" on a global means: only this file can see it.
 * These variables remember the calculator's state between clicks.
 */

/* HWND is a "handle to a window". It is an ID that Windows gives us.
 * We keep the display's handle so we can change its text later. */
static HWND display;

/* The text shown in the display. In C, a string is an array of chars
 * that ends with a special zero character: '\0'. */
static char screen[32] = "0";

/* The first number of the operation, for example the 12 in "12 + 5". */
static double firstNumber = 0;

/* The operator waiting to run: '+', '-', '*', '/'.
 * The value 0 means "no operator yet". A char is just a small number. */
static char pendingOperator = 0;

/* 1 means: the next digit starts a new number (clear the screen first).
 * 0 means: the next digit is added to the end of the current number.
 * C has no "bool" by default in older versions, so we use int 1 and 0. */
static int startNewNumber = 1;

/* ------------------------------------------------------------------ */
/* Calculator logic                                                    */
/* ------------------------------------------------------------------ */

/* Copies our "screen" text into the display control on the window. */
static void UpdateDisplay(void)
{
    SetWindowTextA(display, screen);
}

/* Writes a number into "screen" as text. */
static void ShowNumber(double value)
{
    /*
     * snprintf works like printf, but writes into a char array.
     * sizeof(screen) is the size of the array (32), so it never overflows.
     * "%g" prints a number in a short form: 5 instead of 5.000000.
     */
    snprintf(screen, sizeof(screen), "%g", value);
}

/*
 * Runs the waiting operation: firstNumber (operator) current number.
 * Puts the result in "screen" and in firstNumber.
 */
static void RunPendingOperation(void)
{
    /* atof = "ASCII to float". It reads text like "12.5" as a number. */
    double secondNumber = atof(screen);
    double result = 0;

    /* switch picks a branch by the value of pendingOperator. */
    switch (pendingOperator) {
    case '+': result = firstNumber + secondNumber; break;
    case '-': result = firstNumber - secondNumber; break;
    case '*': result = firstNumber * secondNumber; break;
    case '/':
        if (secondNumber == 0) {
            /* We cannot divide by zero. Show an error and reset. */
            snprintf(screen, sizeof(screen), "Error");
            firstNumber = 0;
            pendingOperator = 0;
            return; /* Leave the function now. */
        }
        result = firstNumber / secondNumber;
        break;
    default:
        /* No operator is waiting. The result is just the current number. */
        result = secondNumber;
        break;
    }
    /* Without "break", C would keep running into the next case. */

    firstNumber = result;
    ShowNumber(result);
}

/* Called when the user clicks a digit button, '0' to '9'. */
static void PressDigit(char digit)
{
    /* strlen gives the number of chars before the '\0' at the end. */
    size_t length = strlen(screen);

    /* Start a fresh number, or replace a lone "0" so we don't get "07". */
    if (startNewNumber || strcmp(screen, "0") == 0) {
        screen[0] = digit;
        screen[1] = '\0'; /* End the string right after the digit. */
        startNewNumber = 0;
    }
    /* Otherwise add the digit to the end, if there is still room.
     * We need one free place for the digit and one for '\0'. */
    else if (length < sizeof(screen) - 1) {
        screen[length] = digit;
        screen[length + 1] = '\0';
    }
}

/* Called when the user clicks +, -, * or / */
static void PressOperator(char op)
{
    /* If an operation is already waiting, finish it first.
     * This makes "2 + 3 + 4" work step by step. */
    if (pendingOperator != 0 && !startNewNumber) {
        RunPendingOperation();
    } else {
        firstNumber = atof(screen);
    }

    pendingOperator = op;
    startNewNumber = 1; /* The next digit begins the second number. */
}

/* Called when the user clicks = */
static void PressEquals(void)
{
    if (pendingOperator != 0) {
        RunPendingOperation();
        pendingOperator = 0;
    }
    startNewNumber = 1;
}

/* Called when the user clicks C (clear). Resets everything. */
static void PressClear(void)
{
    snprintf(screen, sizeof(screen), "0");
    firstNumber = 0;
    pendingOperator = 0;
    startNewNumber = 1;
}

/*
 * Decides what to do with a clicked button.
 * "label" is the button's text, for example "7" or "+".
 * label[0] is the first char of that text.
 */
static void HandleButton(const char *label)
{
    char key = label[0];

    if (key >= '0' && key <= '9') {
        /* Chars are numbers, so we can compare them with < and >. */
        PressDigit(key);
    } else if (key == 'C') {
        PressClear();
    } else if (key == '=') {
        PressEquals();
    } else {
        PressOperator(key);
    }

    UpdateDisplay();
}

/* ------------------------------------------------------------------ */
/* Window setup                                                        */
/* ------------------------------------------------------------------ */

/* Creates the display and the 16 buttons inside the main window. */
static void CreateControls(HWND window)
{
    int i; /* Loop counter. */

    /*
     * The display is a "STATIC" control: a box that shows text.
     * WS_CHILD   = it lives inside our window.
     * WS_VISIBLE = show it right away.
     * WS_BORDER  = draw a thin border.
     * SS_RIGHT   = align the text to the right, like a real calculator.
     */
    display = CreateWindowA(
        "STATIC", screen,
        WS_CHILD | WS_VISIBLE | WS_BORDER | SS_RIGHT | SS_CENTERIMAGE,
        MARGIN, MARGIN,                    /* x, y position           */
        4 * BUTTON_SIZE, DISPLAY_HEIGHT,   /* width, height           */
        window, NULL, NULL, NULL);

    /* A bigger font for the display, so the numbers are easy to read. */
    HFONT bigFont = CreateFontA(32, 0, 0, 0, FW_NORMAL, 0, 0, 0,
                                DEFAULT_CHARSET, 0, 0, 0, 0, "Segoe UI");
    SendMessageA(display, WM_SETFONT, (WPARAM)bigFont, TRUE);

    /* One loop makes all 16 buttons. */
    for (i = 0; i < BUTTON_COUNT; i++) {
        /* Turn the index (0..15) into a row and a column (0..3).
         * "/" on ints drops the remainder. "%" gives the remainder. */
        int row = i / 4;
        int column = i % 4;

        int x = MARGIN + column * BUTTON_SIZE;
        int y = MARGIN + DISPLAY_HEIGHT + MARGIN + row * BUTTON_SIZE;

        /*
         * A "BUTTON" control. Its ID is BUTTON_ID_BASE + i.
         * Windows sends that ID back to us when the button is clicked.
         * The ID must be passed in the "menu" slot, cast to HMENU.
         * A cast "(TYPE)value" tells C to treat a value as another type.
         */
        CreateWindowA(
            "BUTTON", labels[i],
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            x, y, BUTTON_SIZE, BUTTON_SIZE,
            window, (HMENU)(INT_PTR)(BUTTON_ID_BASE + i), NULL, NULL);
    }
}

/*
 * WindowProc is called by Windows every time something happens
 * to our window. "msg" says what happened. wParam and lParam hold
 * extra details. Their meaning depends on the message.
 *
 * CALLBACK means Windows calls this function, not our own code.
 */
LRESULT CALLBACK WindowProc(HWND window, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_CREATE:
        /* The window was just created. Add the display and buttons. */
        CreateControls(window);
        return 0;

    case WM_COMMAND: {
        /* A control sent us a command, for example a button click.
         * LOWORD takes the lower half of wParam. That half is the ID. */
        int id = LOWORD(wParam);
        int index = id - BUTTON_ID_BASE;

        /* Make sure the ID belongs to one of our buttons. */
        if (index >= 0 && index < BUTTON_COUNT) {
            HandleButton(labels[index]);
        }
        return 0;
    }

    case WM_DESTROY:
        /* The window is closing. Tell the message loop to stop. */
        PostQuitMessage(0);
        return 0;
    }

    /* For every message we don't handle, let Windows do the default. */
    return DefWindowProcA(window, msg, wParam, lParam);
}

/* ------------------------------------------------------------------ */
/* Program entry point                                                 */
/* ------------------------------------------------------------------ */

/*
 * A normal C program starts at main(). A Windows GUI program starts
 * at WinMain() instead. Windows passes in:
 *   instance     - a handle to this running program
 *   prevInstance - always NULL today (left over from 16-bit Windows)
 *   commandLine  - the command-line arguments as one string
 *   showCommand  - how to show the window (normal, minimized, ...)
 */
int WINAPI WinMain(HINSTANCE instance, HINSTANCE prevInstance,
                   LPSTR commandLine, int showCommand)
{
    /* "= {0}" fills every field of the struct with zero. */
    WNDCLASSA windowClass = {0};
    RECT size;
    MSG msg;
    HWND window;

    /* These two are unused. This line tells the compiler "I know". */
    (void)prevInstance;
    (void)commandLine;

    /* Step 1: describe our kind of window and register it. */
    windowClass.lpfnWndProc = WindowProc; /* Our message handler.    */
    windowClass.hInstance = instance;
    windowClass.hCursor = LoadCursor(NULL, IDC_ARROW);
    windowClass.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    windowClass.lpszClassName = "CalculatorWindow";
    RegisterClassA(&windowClass);

    /*
     * Step 2: work out the window size.
     * We know the size we want for the inside (the "client area").
     * AdjustWindowRect adds room for the title bar and borders.
     * "&size" passes the address of "size", so the function can change it.
     */
    size.left = 0;
    size.top = 0;
    size.right = MARGIN + 4 * BUTTON_SIZE + MARGIN;
    size.bottom = MARGIN + DISPLAY_HEIGHT + MARGIN + 4 * BUTTON_SIZE + MARGIN;
    AdjustWindowRect(&size, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, FALSE);

    /* Step 3: create the main window. This sends WM_CREATE. */
    window = CreateWindowA(
        "CalculatorWindow", "Calculator",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT,
        size.right - size.left, size.bottom - size.top,
        NULL, NULL, instance, NULL);

    ShowWindow(window, showCommand);

    /*
     * Step 4: the message loop.
     * GetMessage waits for the next message. It returns 0 when
     * PostQuitMessage was called, so the loop ends and the program exits.
     */
    while (GetMessageA(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg); /* Turns key presses into characters. */
        DispatchMessageA(&msg); /* Sends the message to WindowProc.   */
    }

    return 0;
}
