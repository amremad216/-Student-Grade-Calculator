#define _CRT_SECURE_NO_WARNINGS   
#ifdef UNICODE
#undef UNICODE
#endif
#ifdef _UNICODE
#undef _UNICODE
#endif

#include <windows.h>
#include <commctrl.h>
#include <cstdio>
#include <cstdlib>
#include <string>
#include "sqlite3.h"

#pragma comment(lib, "comctl32.lib")
#pragma comment(linker, "\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

using namespace std;


const int NUM_SUBJECTS = 3;           
const int MAX_NAME_LENGTH = 50;
const double PASS_AVERAGE = 50.0;      
const double MIN_SUBJECT_MARK = 40.0; 

const int ID_NAME = 101;
const int ID_MARK1 = 102;             
const int ID_ADD = 110;
const int ID_CLEAR = 111;
const int ID_DELETE = 112;
const int ID_LIST = 113;
const int ID_SUMMARY = 114;

HWND hName, hList, hSummary;
HWND hMark[NUM_SUBJECTS];
sqlite3* db = NULL;




string getText(HWND box) {
    char buffer[256];
    GetWindowTextA(box, buffer, 256);
    return string(buffer);
}


string trim(const string& text) {
    size_t start = text.find_first_not_of(" \t");
    if (start == string::npos) {
        return "";
    }
    size_t end = text.find_last_not_of(" \t");
    return text.substr(start, end - start + 1);
}


bool parseMark(const string& text, double& value) {
    if (text.empty()) {
        return false;
    }
    char* endPosition;
    value = strtod(text.c_str(), &endPosition);
    if (*endPosition != '\0') {
        return false;                         
    }
    return (value >= 0 && value <= 100);    
}


char gradeFor(double average) {
    if (average >= 90) {
        return 'A';
    }
    else if (average >= 80) {
        return 'B';
    }
    else if (average >= 70) {
        return 'C';
    }
    else if (average >= 60) {
        return 'D';
    }
    else if (average >= 50) {
        return 'E';
    }
    else {
        return 'F';
    }
}


bool openDatabase() {
   
    char path[MAX_PATH];
    GetModuleFileNameA(NULL, path, MAX_PATH);
    string dbPath = path;
    size_t slash = dbPath.find_last_of("\\/");
    dbPath = dbPath.substr(0, slash + 1) + "students.db";

    if (sqlite3_open(dbPath.c_str(), &db) != SQLITE_OK) {
        MessageBoxA(NULL, "Cannot open the database file.", "Database error", MB_ICONERROR);
        return false;
    }

    
    const char* createTable =
        "CREATE TABLE IF NOT EXISTS students ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "name TEXT NOT NULL,"
        "mark1 REAL NOT NULL,"
        "mark2 REAL NOT NULL,"
        "mark3 REAL NOT NULL);";

    if (sqlite3_exec(db, createTable, NULL, NULL, NULL) != SQLITE_OK) {
        MessageBoxA(NULL, "Cannot create the students table.", "Database error", MB_ICONERROR);
        return false;
    }
    return true;
}


void refreshList() {
    ListView_DeleteAllItems(hList);

    int totalStudents = 0;
    int passedCount = 0;
    int failedCount = 0;
    double sumOfAverages = 0;
    double topAverage = -1;
    string topStudent = "";

    sqlite3_stmt* stmt;
    const char* sql = "SELECT id, name, mark1, mark2, mark3 FROM students ORDER BY id;";
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        return;
    }

    int row = 0;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        int id = sqlite3_column_int(stmt, 0);
        string name = (const char*)sqlite3_column_text(stmt, 1);
        double marks[NUM_SUBJECTS];
        double totalMarks = 0;
        double lowestMark = 100;

        
        for (int s = 0; s < NUM_SUBJECTS; s++) {
            marks[s] = sqlite3_column_double(stmt, 2 + s);
            totalMarks = totalMarks + marks[s];         
            if (marks[s] < lowestMark) {
                lowestMark = marks[s];
            }
        }

        double average = totalMarks / NUM_SUBJECTS;      
        char grade = gradeFor(average);

       
        bool passed = (average >= PASS_AVERAGE && lowestMark >= MIN_SUBJECT_MARK);

        string status;
        if (passed) {
           
            if (average >= 85) {
                status = "PASSED - Excellent";
            }
            else {
                status = "PASSED";
            }
            passedCount++;
        }
        else {
           
            if (average < PASS_AVERAGE) {
                status = "FAILED - average below 50";
            }
            else {
                status = "FAILED - a subject below 40";
            }
            failedCount++;
        }

        
        totalStudents++;
        sumOfAverages = sumOfAverages + average;
        if (average > topAverage) {
            topAverage = average;
            topStudent = name;
        }

       
        char text[64];
        LVITEM item;
        ZeroMemory(&item, sizeof(item));
        item.mask = LVIF_TEXT | LVIF_PARAM;
        item.iItem = row;
        item.iSubItem = 0;
        item.lParam = id;                               
        sprintf(text, "%d", id);
        item.pszText = text;
        ListView_InsertItem(hList, &item);

        ListView_SetItemText(hList, row, 1, (LPSTR)name.c_str());
        for (int s = 0; s < NUM_SUBJECTS; s++) {
            sprintf(text, "%g", marks[s]);
            ListView_SetItemText(hList, row, 2 + s, text);
        }
        sprintf(text, "%g", totalMarks);
        ListView_SetItemText(hList, row, 5, text);
        sprintf(text, "%.2f", average);
        ListView_SetItemText(hList, row, 6, text);
        sprintf(text, "%c", grade);
        ListView_SetItemText(hList, row, 7, text);
        ListView_SetItemText(hList, row, 8, (LPSTR)status.c_str());

        row++;
    }
    sqlite3_finalize(stmt);

    
    char summary[512];
    if (totalStudents == 0) {
        sprintf(summary, "No students yet. Add the first student above.\r\n"
                         "Grades: A >= 90, B >= 80, C >= 70, D >= 60, E >= 50, F < 50.   "
                         "Pass rule: average >= 50 AND every subject >= 40.");
    }
    else {
       
        double classAverage = sumOfAverages / totalStudents;
        double passRate = passedCount * 100.0 / totalStudents;
        sprintf(summary,
                "Students: %d    Passed: %d    Failed: %d    Class average: %.2f    "
                "Pass rate: %.1f%%    Top student: %s (%.2f)\r\n"
                "Grades: A >= 90, B >= 80, C >= 70, D >= 60, E >= 50, F < 50.   "
                "Pass rule: average >= 50 AND every subject >= 40.",
                totalStudents, passedCount, failedCount, classAverage,
                passRate, topStudent.c_str(), topAverage);
    }
    SetWindowTextA(hSummary, summary);
}


void clearFields() {
    SetWindowTextA(hName, "");
    for (int i = 0; i < NUM_SUBJECTS; i++) {
        SetWindowTextA(hMark[i], "");
    }
    SetFocus(hName);
}

void addStudent(HWND window) {
   
    string name = trim(getText(hName));
    if (name.empty() || (int)name.size() > MAX_NAME_LENGTH) {
        MessageBoxA(window, "Please enter a student name (maximum 50 characters).",
                    "Invalid name", MB_ICONWARNING);
        SetFocus(hName);
        return;
    }

    
    double marks[NUM_SUBJECTS];
    for (int i = 0; i < NUM_SUBJECTS; i++) {
        if (!parseMark(trim(getText(hMark[i])), marks[i])) {
            char message[100];
            sprintf(message, "Subject %d mark must be a number from 0 to 100.", i + 1);
            MessageBoxA(window, message, "Invalid mark", MB_ICONWARNING);
            SetFocus(hMark[i]);
            return;
        }
    }

   
    sqlite3_stmt* stmt;
    const char* sql = "INSERT INTO students (name, mark1, mark2, mark3) VALUES (?, ?, ?, ?);";
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        MessageBoxA(window, "Database error while saving.", "Error", MB_ICONERROR);
        return;
    }
    sqlite3_bind_text(stmt, 1, name.c_str(), -1, SQLITE_TRANSIENT);
    for (int i = 0; i < NUM_SUBJECTS; i++) {
        sqlite3_bind_double(stmt, 2 + i, marks[i]);
    }
    int result = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (result != SQLITE_DONE) {
        MessageBoxA(window, "Could not save the student.", "Error", MB_ICONERROR);
        return;
    }

    clearFields();
    refreshList();
}

void deleteSelected(HWND window) {
    int selected = ListView_GetNextItem(hList, -1, LVNI_SELECTED);
    if (selected == -1) {
        MessageBoxA(window, "Please select a student from the list first.",
                    "Nothing selected", MB_ICONINFORMATION);
        return;
    }

    if (MessageBoxA(window, "Delete the selected student?", "Confirm delete",
                    MB_YESNO | MB_ICONQUESTION) != IDYES) {
        return;
    }

    
    LVITEM item;
    ZeroMemory(&item, sizeof(item));
    item.mask = LVIF_PARAM;
    item.iItem = selected;
    ListView_GetItem(hList, &item);

    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(db, "DELETE FROM students WHERE id = ?;", -1, &stmt, NULL) == SQLITE_OK) {
        sqlite3_bind_int(stmt, 1, (int)item.lParam);
        sqlite3_step(stmt);
        sqlite3_finalize(stmt);
    }
    refreshList();
}



void addColumn(int index, const char* title, int width) {
    LVCOLUMN column;
    ZeroMemory(&column, sizeof(column));
    column.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
    column.pszText = (LPSTR)title;
    column.cx = width;
    column.iSubItem = index;
    ListView_InsertColumn(hList, index, &column);
}

void createControls(HWND window) {
    HINSTANCE inst = GetModuleHandle(NULL);

    
    HWND title = CreateWindowA("STATIC", "Student Grade Calculator", WS_CHILD | WS_VISIBLE,
                               20, 12, 500, 30, window, NULL, inst, NULL);
    HFONT titleFont = CreateFontA(26, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                  OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                                  DEFAULT_PITCH, "Segoe UI");
    SendMessageA(title, WM_SETFONT, (WPARAM)titleFont, TRUE);

   
    CreateWindowA("BUTTON", " Add new student ", WS_CHILD | WS_VISIBLE | BS_GROUPBOX,
                  20, 52, 920, 80, window, NULL, inst, NULL);

    CreateWindowA("STATIC", "Name:", WS_CHILD | WS_VISIBLE, 35, 90, 45, 20, window, NULL, inst, NULL);
    hName = CreateWindowA("EDIT", "", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
                          85, 86, 200, 26, window, (HMENU)(INT_PTR)ID_NAME, inst, NULL);

    
    for (int i = 0; i < NUM_SUBJECTS; i++) {
        char label[20];
        sprintf(label, "Subject %d:", i + 1);
        int x = 305 + i * 140;
        CreateWindowA("STATIC", label, WS_CHILD | WS_VISIBLE, x, 90, 65, 20, window, NULL, inst, NULL);
        hMark[i] = CreateWindowA("EDIT", "", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
                                 x + 68, 86, 60, 26, window, (HMENU)(INT_PTR)(ID_MARK1 + i), inst, NULL);
    }

    CreateWindowA("BUTTON", "Add Student", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                  730, 84, 100, 30, window, (HMENU)(INT_PTR)ID_ADD, inst, NULL);
    CreateWindowA("BUTTON", "Clear", WS_CHILD | WS_VISIBLE,
                  838, 84, 90, 30, window, (HMENU)(INT_PTR)ID_CLEAR, inst, NULL);

   
    hList = CreateWindowA(WC_LISTVIEWA, "", WS_CHILD | WS_VISIBLE | WS_BORDER | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
                          20, 145, 920, 320, window, (HMENU)(INT_PTR)ID_LIST, inst, NULL);
    ListView_SetExtendedListViewStyle(hList, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);

    addColumn(0, "ID", 45);
    addColumn(1, "Name", 190);
    addColumn(2, "Subject 1", 75);
    addColumn(3, "Subject 2", 75);
    addColumn(4, "Subject 3", 75);
    addColumn(5, "Total", 65);
    addColumn(6, "Average", 75);
    addColumn(7, "Grade", 55);
    addColumn(8, "Status", 245);

    CreateWindowA("BUTTON", "Delete Selected", WS_CHILD | WS_VISIBLE,
                  20, 475, 140, 30, window, (HMENU)(INT_PTR)ID_DELETE, inst, NULL);

   
    hSummary = CreateWindowA("STATIC", "", WS_CHILD | WS_VISIBLE,
                             20, 520, 920, 50, window, (HMENU)(INT_PTR)ID_SUMMARY, inst, NULL);

    
    HFONT normalFont = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
    HWND child = GetWindow(window, GW_CHILD);
    while (child != NULL) {
        if (child != title) {
            SendMessageA(child, WM_SETFONT, (WPARAM)normalFont, TRUE);
        }
        child = GetWindow(child, GW_HWNDNEXT);
    }
}



LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {

    case WM_CREATE:
        createControls(window);
        if (!openDatabase()) {
            return -1;                
        }
        refreshList();
        return 0;

    case WM_COMMAND:
      
        switch (LOWORD(wParam)) {
        case ID_ADD:
            addStudent(window);
            break;
        case ID_CLEAR:
            clearFields();
            break;
        case ID_DELETE:
            deleteSelected(window);
            break;
        }
        return 0;

    case WM_DESTROY:
        if (db != NULL) {
            sqlite3_close(db);
        }
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(window, message, wParam, lParam);
}


int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int showMode) {
    INITCOMMONCONTROLSEX controls;
    controls.dwSize = sizeof(controls);
    controls.dwICC = ICC_LISTVIEW_CLASSES;
    InitCommonControlsEx(&controls);

    WNDCLASSA wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = "GradeCalcWindow";
    RegisterClassA(&wc);

   
    RECT size = { 0, 0, 960, 585 };
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    AdjustWindowRect(&size, style, FALSE);

    HWND window = CreateWindowA("GradeCalcWindow", "Student Grade Calculator", style,
                                CW_USEDEFAULT, CW_USEDEFAULT,
                                size.right - size.left, size.bottom - size.top,
                                NULL, NULL, instance, NULL);
    if (window == NULL) {
        return 0;
    }
    ShowWindow(window, showMode);

    
    MSG msg;
    while (GetMessageA(&msg, NULL, 0, 0)) {
        if (!IsDialogMessageA(window, &msg)) {    
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
    }
    return (int)msg.wParam;
}
