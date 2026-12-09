/*
 * HomeCare - Smart Home Maintenance Manager
 * Beginner-friendly C hackathon project
 *
 * Compile (GCC):
 *   gcc homecare.c -o homecare
 *
 * Run:
 *   Windows: homecare.exe
 *   macOS/Linux: ./homecare
 *
 * Data files are created automatically in the same folder:
 *   maintenance.txt - current maintenance jobs
 *   history.txt     - completed service records
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>

#define MAX_JOBS 500
#define MAX_HISTORY 2000
#define NAME_LEN 80
#define DATE_LEN 11

typedef struct {
    int id;
    char name[NAME_LEN];
    int gapDays;
    char lastService[DATE_LEN];
    char nextDue[DATE_LEN];
} Job;

typedef struct {
    int jobId;
    char jobName[NAME_LEN];
    char serviceDate[DATE_LEN];
    double amount;
    char nextDue[DATE_LEN];
} ServiceRecord;

Job jobs[MAX_JOBS];
ServiceRecord historyRecords[MAX_HISTORY];
int jobCount = 0;
int historyCount = 0;
int nextId = 1;

/* ---------- Basic input helpers ---------- */

void readLine(const char *prompt, char *buffer, int size) {
    printf("%s", prompt);
    if (fgets(buffer, size, stdin) == NULL) {
        buffer[0] = '\0';
        return;
    }
    buffer[strcspn(buffer, "\n")] = '\0';
}

int readInt(const char *prompt, int minValue, int maxValue) {
    char line[100];
    int value;
    char extra;

    while (1) {
        readLine(prompt, line, sizeof(line));
        if (sscanf(line, "%d %c", &value, &extra) == 1 &&
            value >= minValue && value <= maxValue) {
            return value;
        }
        printf("Please enter a number between %d and %d.\n",
               minValue, maxValue);
    }
}

double readAmount(const char *prompt) {
    char line[100];
    double value;
    char extra;

    while (1) {
        readLine(prompt, line, sizeof(line));
        if (sscanf(line, "%lf %c", &value, &extra) == 1 &&
            value >= 0.0 && value <= 100000000.0) {
            return value;
        }
        printf("Please enter a valid non-negative amount.\n");
    }
}

void pauseScreen(void) {
    char temp[8];
    printf("\nPress Enter to continue...");
    fgets(temp, sizeof(temp), stdin);
}

/* ---------- Date helpers ---------- */

/* Accepts a real calendar date in YYYY-MM-DD format. */
int parseDate(const char *text, struct tm *result) {
    int year, month, day;
    char extra;
    struct tm value;
    time_t stamp;
    char check[DATE_LEN];

    if (sscanf(text, "%4d-%2d-%2d%c", &year, &month, &day, &extra) != 3)
        return 0;
    if (year < 1900 || month < 1 || month > 12 || day < 1 || day > 31)
        return 0;

    memset(&value, 0, sizeof(value));
    value.tm_year = year - 1900;
    value.tm_mon = month - 1;
    value.tm_mday = day;
    value.tm_hour = 12; /* avoids daylight-saving boundary issues */
    value.tm_isdst = -1;

    stamp = mktime(&value);
    if (stamp == (time_t)-1)
        return 0;

    if (strftime(check, sizeof(check), "%Y-%m-%d", &value) == 0)
        return 0;
    if (strcmp(check, text) != 0)
        return 0;

    if (result != NULL)
        *result = value;
    return 1;
}

void formatDate(const struct tm *date, char output[DATE_LEN]) {
    strftime(output, DATE_LEN, "%Y-%m-%d", date);
}

void todayString(char output[DATE_LEN]) {
    time_t now = time(NULL);
    struct tm *local = localtime(&now);
    if (local == NULL) {
        strcpy(output, "2026-01-01");
        return;
    }
    formatDate(local, output);
}

int dateToDayNumber(const char *date) {
    struct tm value;
    if (!parseDate(date, &value))
        return -999999;
    return (int)((mktime(&value) + 43200) / 86400);
}

int daysBetween(const char *from, const char *to) {
    int a = dateToDayNumber(from);
    int b = dateToDayNumber(to);
    if (a == -999999 || b == -999999)
        return 999999;
    return b - a;
}

void addDays(const char *date, int days, char output[DATE_LEN]) {
    struct tm value;
    if (!parseDate(date, &value)) {
        strcpy(output, date);
        return;
    }
    value.tm_mday += days;
    value.tm_isdst = -1;
    mktime(&value);
    formatDate(&value, output);
}

void readValidDate(const char *prompt, char output[DATE_LEN]) {
    char line[100];
    while (1) {
        readLine(prompt, line, sizeof(line));
        if (parseDate(line, NULL)) {
            strcpy(output, line);
            return;
        }
        printf("Invalid date. Use YYYY-MM-DD (example: 2026-11-28).\n");
    }
}

/* ---------- File storage ---------- */

void saveJobs(void) {
    FILE *file = fopen("maintenance.txt", "w");
    int i;
    if (file == NULL) {
        printf("Error: Could not save maintenance.txt\n");
        return;
    }
    for (i = 0; i < jobCount; i++) {
        fprintf(file, "%d|%s|%d|%s|%s\n",
                jobs[i].id, jobs[i].name, jobs[i].gapDays,
                jobs[i].lastService, jobs[i].nextDue);
    }
    fclose(file);
}

void saveHistoryRecord(const ServiceRecord *record) {
    FILE *file = fopen("history.txt", "a");
    if (file == NULL) {
        printf("Error: Could not open history.txt\n");
        return;
    }
    fprintf(file, "%d|%s|%s|%.2f|%s\n",
            record->jobId, record->jobName, record->serviceDate,
            record->amount, record->nextDue);
    fclose(file);
}

void loadJobs(void) {
    FILE *file = fopen("maintenance.txt", "r");
    char line[300];
    if (file == NULL)
        return;

    while (fgets(line, sizeof(line), file) != NULL && jobCount < MAX_JOBS) {
        Job item;
        char *part;
        line[strcspn(line, "\r\n")] = '\0';

        part = strtok(line, "|");
        if (!part) continue;
        item.id = atoi(part);

        part = strtok(NULL, "|");
        if (!part) continue;
        strncpy(item.name, part, NAME_LEN - 1);
        item.name[NAME_LEN - 1] = '\0';

        part = strtok(NULL, "|");
        if (!part) continue;
        item.gapDays = atoi(part);

        part = strtok(NULL, "|");
        if (!part) continue;
        strncpy(item.lastService, part, DATE_LEN - 1);
        item.lastService[DATE_LEN - 1] = '\0';

        part = strtok(NULL, "|");
        if (!part) continue;
        strncpy(item.nextDue, part, DATE_LEN - 1);
        item.nextDue[DATE_LEN - 1] = '\0';

        if (item.id > 0 && item.gapDays > 0 &&
            parseDate(item.lastService, NULL) &&
            parseDate(item.nextDue, NULL)) {
            jobs[jobCount++] = item;
            if (item.id >= nextId)
                nextId = item.id + 1;
        }
    }
    fclose(file);
}

void loadHistory(void) {
    FILE *file = fopen("history.txt", "r");
    char line[300];
    if (file == NULL)
        return;

    while (fgets(line, sizeof(line), file) != NULL &&
           historyCount < MAX_HISTORY) {
        ServiceRecord item;
        char *part;
        line[strcspn(line, "\r\n")] = '\0';

        part = strtok(line, "|");
        if (!part) continue;
        item.jobId = atoi(part);

        part = strtok(NULL, "|");
        if (!part) continue;
        strncpy(item.jobName, part, NAME_LEN - 1);
        item.jobName[NAME_LEN - 1] = '\0';

        part = strtok(NULL, "|");
        if (!part) continue;
        strncpy(item.serviceDate, part, DATE_LEN - 1);
        item.serviceDate[DATE_LEN - 1] = '\0';

        part = strtok(NULL, "|");
        if (!part) continue;
        item.amount = atof(part);

        part = strtok(NULL, "|");
        if (!part) continue;
        strncpy(item.nextDue, part, DATE_LEN - 1);
        item.nextDue[DATE_LEN - 1] = '\0';

        if (item.jobId > 0 && item.amount >= 0 &&
            parseDate(item.serviceDate, NULL) &&
            parseDate(item.nextDue, NULL)) {
            historyRecords[historyCount++] = item;
        }
    }
    fclose(file);
}

/* ---------- Sample data ---------- */

/* Sample records are created only the first time the app is run. */
void createSampleDataIfNeeded(void) {
    char today[DATE_LEN], d1[DATE_LEN], d2[DATE_LEN], d3[DATE_LEN];
    char last1[DATE_LEN], last2[DATE_LEN], last3[DATE_LEN];
    ServiceRecord sample;

    if (jobCount > 0)
        return;

    todayString(today);
    addDays(today, 2, d1);
    addDays(today, 5, d2);
    addDays(today, 18, d3);

    addDays(d1, -90, last1);
    addDays(d2, -180, last2);
    addDays(d3, -30, last3);

    jobs[0].id = 1;
    strcpy(jobs[0].name, "AC Service");
    jobs[0].gapDays = 90;
    strcpy(jobs[0].lastService, last1);
    strcpy(jobs[0].nextDue, d1);

    jobs[1].id = 2;
    strcpy(jobs[1].name, "Water Filter Change");
    jobs[1].gapDays = 180;
    strcpy(jobs[1].lastService, last2);
    strcpy(jobs[1].nextDue, d2);

    jobs[2].id = 3;
    strcpy(jobs[2].name, "Pest Control");
    jobs[2].gapDays = 30;
    strcpy(jobs[2].lastService, last3);
    strcpy(jobs[2].nextDue, d3);

    jobCount = 3;
    nextId = 4;
    saveJobs();

    sample.jobId = 1;
    strcpy(sample.jobName, "AC Service");
    addDays(today, -60, sample.serviceDate);
    sample.amount = 1500.00;
    addDays(sample.serviceDate, 90, sample.nextDue);
    saveHistoryRecord(&sample);

    sample.jobId = 2;
    strcpy(sample.jobName, "Water Filter Change");
    addDays(today, -45, sample.serviceDate);
    sample.amount = 850.00;
    addDays(sample.serviceDate, 180, sample.nextDue);
    saveHistoryRecord(&sample);

    loadHistory();
}

/* ---------- Application features ---------- */

void addJob(void) {
    Job item;
    if (jobCount >= MAX_JOBS) {
        printf("Job limit reached.\n");
        return;
    }

    printf("\n--- ADD MAINTENANCE JOB ---\n");
    item.id = nextId++;

    while (1) {
        readLine("Enter job name (no | character): ",
                 item.name, sizeof(item.name));
        if (strlen(item.name) == 0) {
            printf("Job name cannot be empty.\n");
        } else if (strchr(item.name, '|') != NULL) {
            printf("Please do not use the | character in the name.\n");
        } else {
            break;
        }
    }

    item.gapDays = readInt("Repeat interval in days: ", 1, 36500);
    readValidDate("Last service date (YYYY-MM-DD): ", item.lastService);
    addDays(item.lastService, item.gapDays, item.nextDue);

    jobs[jobCount++] = item;
    saveJobs();

    printf("\nJob added successfully!\n");
    printf("Job ID: %d\nNext due date: %s\n", item.id, item.nextDue);
}

void viewAllJobs(void) {
    int i;
    printf("\n================ ALL MAINTENANCE JOBS ================\n");
    if (jobCount == 0) {
        printf("No maintenance jobs found.\n");
        return;
    }

    printf("%-5s %-25s %-10s %-14s %-14s\n",
           "ID", "JOB", "GAP(DAYS)", "LAST SERVICE", "NEXT DUE");
    printf("---------------------------------------------------------------------\n");
    for (i = 0; i < jobCount; i++) {
        printf("%-5d %-25.25s %-10d %-14s %-14s\n",
               jobs[i].id, jobs[i].name, jobs[i].gapDays,
               jobs[i].lastService, jobs[i].nextDue);
    }
}

void showJobsDueThisWeek(void) {
    int i, found = 0;
    char today[DATE_LEN];
    todayString(today);

    printf("\n--- JOBS DUE THIS WEEK (including overdue jobs) ---\n");
    printf("Today: %s\n\n", today);

    for (i = 0; i < jobCount; i++) {
        int remaining = daysBetween(today, jobs[i].nextDue);
        if (remaining <= 7) {
            found = 1;
            printf("ID: %d | %s\n", jobs[i].id, jobs[i].name);
            printf("Due date: %s | ", jobs[i].nextDue);
            if (remaining < 0)
                printf("OVERDUE by %d day(s)\n", -remaining);
            else if (remaining == 0)
                printf("DUE TODAY\n");
            else
                printf("Due in %d day(s)\n", remaining);
            printf("------------------------------------------\n");
        }
    }

    if (!found)
        printf("No jobs are due in the next 7 days.\n");
}

int findJobIndex(int id) {
    int i;
    for (i = 0; i < jobCount; i++) {
        if (jobs[i].id == id)
            return i;
    }
    return -1;
}

void markJobCompleted(void) {
    int id, index;
    char serviceDate[DATE_LEN];
    char newDue[DATE_LEN];
    double amount;
    ServiceRecord record;

    printf("\n--- MARK JOB AS COMPLETED ---\n");
    if (jobCount == 0) {
        printf("No jobs available.\n");
        return;
    }

    viewAllJobs();
    id = readInt("\nEnter the Job ID to complete: ", 1, 1000000);
    index = findJobIndex(id);

    if (index == -1) {
        printf("Job ID not found.\n");
        return;
    }

    printf("Selected: %s\n", jobs[index].name);
    readValidDate("Completion date (YYYY-MM-DD): ", serviceDate);
    amount = readAmount("Amount spent (Rs.): ");

    addDays(serviceDate, jobs[index].gapDays, newDue);

    record.jobId = jobs[index].id;
    strcpy(record.jobName, jobs[index].name);
    strcpy(record.serviceDate, serviceDate);
    record.amount = amount;
    strcpy(record.nextDue, newDue);

    if (historyCount < MAX_HISTORY)
        historyRecords[historyCount++] = record;
    saveHistoryRecord(&record);

    strcpy(jobs[index].lastService, serviceDate);
    strcpy(jobs[index].nextDue, newDue);
    saveJobs();

    printf("\nMaintenance marked as completed!\n");
    printf("Amount recorded: Rs. %.2f\n", amount);
    printf("Next service date: %s\n", newDue);
}

void viewJobHistory(void) {
    int id, i, found = 0;

    printf("\n--- JOB SERVICE HISTORY ---\n");
    if (jobCount == 0 && historyCount == 0) {
        printf("No jobs or history available.\n");
        return;
    }

    viewAllJobs();
    id = readInt("\nEnter Job ID to view its history: ", 1, 1000000);

    printf("\nHistory for Job ID %d:\n", id);
    printf("%-16s %-14s %-14s\n", "SERVICE DATE", "AMOUNT (Rs.)", "NEXT DUE");
    printf("-----------------------------------------------\n");

    for (i = 0; i < historyCount; i++) {
        if (historyRecords[i].jobId == id) {
            found = 1;
            printf("%-16s Rs. %-10.2f %-14s\n",
                   historyRecords[i].serviceDate,
                   historyRecords[i].amount,
                   historyRecords[i].nextDue);
        }
    }

    if (!found)
        printf("No completed service records found for this job.\n");
}

void yearlyExpenses(void) {
    int year, i, found = 0;
    double total = 0.0;
    char dateYear[5];

    printf("\n--- YEARLY EXPENSE REPORT ---\n");
    year = readInt("Enter year (e.g. 2026): ", 1900, 9999);

    printf("\nExpenses recorded during %d:\n", year);
    printf("%-14s %-25s %-12s\n", "DATE", "JOB", "AMOUNT (Rs.)");
    printf("------------------------------------------------------\n");

    for (i = 0; i < historyCount; i++) {
        strncpy(dateYear, historyRecords[i].serviceDate, 4);
        dateYear[4] = '\0';

        if (atoi(dateYear) == year) {
            found = 1;
            printf("%-14s %-25.25s Rs. %-10.2f\n",
                   historyRecords[i].serviceDate,
                   historyRecords[i].jobName,
                   historyRecords[i].amount);
            total += historyRecords[i].amount;
        }
    }

    if (!found)
        printf("No expenses recorded for %d.\n", year);

    printf("------------------------------------------------------\n");
    printf("TOTAL SPENT IN %d: Rs. %.2f\n", year, total);
}

void searchJob(void) {
    char keyword[NAME_LEN];
    int i, found = 0;

    printf("\n--- SEARCH MAINTENANCE JOB ---\n");
    readLine("Enter job name or part of name: ", keyword, sizeof(keyword));

    if (strlen(keyword) == 0) {
        printf("Search text cannot be empty.\n");
        return;
    }

    for (i = 0; i < jobCount; i++) {
        char nameCopy[NAME_LEN];
        char keyCopy[NAME_LEN];
        int j;

        strncpy(nameCopy, jobs[i].name, NAME_LEN);
        strncpy(keyCopy, keyword, NAME_LEN);
        nameCopy[NAME_LEN - 1] = '\0';
        keyCopy[NAME_LEN - 1] = '\0';

        for (j = 0; nameCopy[j]; j++)
            nameCopy[j] = (char)tolower((unsigned char)nameCopy[j]);
        for (j = 0; keyCopy[j]; j++)
            keyCopy[j] = (char)tolower((unsigned char)keyCopy[j]);

        if (strstr(nameCopy, keyCopy) != NULL) {
            found = 1;
            printf("\nID: %d\nJob: %s\nInterval: %d days\nLast service: %s\nNext due: %s\n",
                   jobs[i].id, jobs[i].name, jobs[i].gapDays,
                   jobs[i].lastService, jobs[i].nextDue);
        }
    }

    if (!found)
        printf("No matching job found.\n");
}

/* ---------- Main menu ---------- */

void showMenu(void) {
    printf("\n");
    printf("====================================================\n");
    printf("          HOMECARE - MAINTENANCE MANAGER             \n");
    printf("====================================================\n");
    printf("  1. Add Maintenance Job\n");
    printf("  2. View All Maintenance Jobs\n");
    printf("  3. Show Jobs Due This Week\n");
    printf("  4. Mark Job as Completed\n");
    printf("  5. View Job History\n");
    printf("  6. View Yearly Expenses\n");
    printf("  7. Search Maintenance Job\n");
    printf("  8. Exit\n");
    printf("====================================================\n");
}

int main(void) {
    int choice;

    loadJobs();
    loadHistory();
    createSampleDataIfNeeded();

    printf("\nWelcome to HomeCare!\n");
    printf("Your home maintenance records are stored locally.\n");

    while (1) {
        showMenu();
        choice = readInt("Enter your choice (1-8): ", 1, 8);

        switch (choice) {
            case 1:
                addJob();
                break;
            case 2:
                viewAllJobs();
                break;
            case 3:
                showJobsDueThisWeek();
                break;
            case 4:
                markJobCompleted();
                break;
            case 5:
                viewJobHistory();
                break;
            case 6:
                yearlyExpenses();
                break;
            case 7:
                searchJob();
                break;
            case 8:
                saveJobs();
                printf("\nThank you for using HomeCare. Goodbye!\n");
                return 0;
        }

        pauseScreen();
    }

    return 0;
}
