# Student Grade Calculator (GUI + Database)

A Windows desktop application (C++ / Win32 API) that stores students in a **SQLite database**,
calculates averages, assigns grades and shows pass/fail status.

## Features
- Add new students (name + 3 subject marks) - saved permanently in `students.db`
- Delete a selected student
- Automatic total, average, grade (A-F) and pass/fail status for every student
- Class summary: number of students, passed, failed, class average, pass rate, top student
- Input validation: empty/too long name, marks must be numbers from 0 to 100
- Pass rule: average >= 50 AND every subject >= 40

## How to run (Visual Studio)
1. Open `StudentGradeCalculator.sln` in Visual Studio (needs *Desktop development with C++* + Windows SDK).
2. Choose **x64** and press `Ctrl + F5`.
3. The database file `students.db` is created automatically next to the `.exe`.

## Files
- `main.cpp` - the whole program (window, buttons, database, calculations)
- `sqlite3.c`, `sqlite3.h` - SQLite database library (public domain)

## Team Members
| Name | Student ID |
|------|-----------|
|      |           |
