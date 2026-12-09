# HomeCare - Smart Home Maintenance Manager (C)

## Project summary
HomeCare is a menu-driven C application for scheduling recurring household maintenance, viewing jobs due soon, recording completed services, reviewing service history, and calculating yearly expenses.

## Requirements
- Visual Studio Code
- GCC compiler (MinGW-w64 on Windows, or GCC on Linux/macOS)
- C/C++ extension for VS Code (recommended)

## Files
- `homecare.c` - complete C source code
- `maintenance.txt` - current jobs; created automatically
- `history.txt` - completed service and expense records; created automatically

The program creates sample jobs and sample service history the first time it runs, if there are no saved jobs yet.

## Compile and run in VS Code

1. Extract the ZIP file.
2. Open the extracted `HomeCare_C_Project` folder in VS Code.
3. Open **Terminal > New Terminal**.
4. Check that GCC is installed:

   ```bash
   gcc --version
   ```

5. Compile:

   ```bash
   gcc homecare.c -o homecare
   ```

6. Run on Windows PowerShell:

   ```powershell
   .\homecare.exe
   ```

   Run on macOS/Linux:

   ```bash
   ./homecare
   ```

If `gcc` is not recognized, install a GCC toolchain such as MinGW-w64 and add its `bin` folder to the Windows PATH, then restart VS Code.

## Menu options
1. Add Maintenance Job
2. View All Maintenance Jobs
3. Show Jobs Due This Week (includes overdue jobs)
4. Mark Job as Completed
5. View Job History
6. View Yearly Expenses
7. Search Maintenance Job
8. Exit

## Date format
Always enter dates as `YYYY-MM-DD`, for example `2026-11-28`.

## How recurring dates work
When adding a job, the next due date is calculated as:

`Next due date = Last service date + Repeat interval`

When marking a job complete:

`Next due date = Completion date + Repeat interval`

The completion and cost are appended to `history.txt`, and the current job's last and next dates are updated in `maintenance.txt`.

## Important notes
- Keep both text data files in the same folder as the program.
- Do not manually add the `|` character to job names; it separates fields in the data files.
- The sample records are only inserted when `maintenance.txt` has no valid saved jobs. To start with a clean slate, close the program and remove both `maintenance.txt` and `history.txt`, then run it again (sample data will be recreated).
- This is a local single-user prototype. For a production version, add a database, user accounts, backups, and stronger input validation.
