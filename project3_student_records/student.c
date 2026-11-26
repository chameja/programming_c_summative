/*
 * student.c - core logic: memory management, CRUD, search, sort,
 *             analytics and file persistence.
 */
#include "student.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ======================================================================
 * Utility helpers
 * ==================================================================== */

/* Copy src into dst (size bytes), always NUL-terminating and truncating
 * safely if src is too long. */
void copy_text(char *dst, size_t size, const char *src) {
    size_t len = strlen(src);
    if (len >= size) len = size - 1;
    memcpy(dst, src, len);
    dst[len] = '\0';
}

/* Case-insensitive string comparison (portable replacement for strcasecmp). */
int str_icmp(const char *a, const char *b) {
    while (*a && *b) {
        int ca = tolower((unsigned char)*a), cb = tolower((unsigned char)*b);
        if (ca != cb) return ca - cb;
        a++; b++;
    }
    return tolower((unsigned char)*a) - tolower((unsigned char)*b);
}

/* Returns 1 if needle occurs in haystack, ignoring case. */
int str_icontains(const char *haystack, const char *needle) {
    size_t n = strlen(needle);
    if (n == 0) return 1;
    for (; *haystack; haystack++) {
        size_t i = 0;
        while (i < n && haystack[i] &&
               tolower((unsigned char)haystack[i]) == tolower((unsigned char)needle[i]))
            i++;
        if (i == n) return 1;
    }
    return 0;
}

/* Text is valid if non-empty, not only spaces and free of the file
 * delimiter '|' (which would corrupt the save file). */
int is_valid_text(const char *s) {
    int hasVisible = 0;
    for (; *s; s++) {
        if (*s == '|') return 0;
        if (!isspace((unsigned char)*s)) hasVisible = 1;
    }
    return hasVisible;
}

const char *status_message(Status s) {
    switch (s) {
        case OK:            return "Success";
        case ERR_MEMORY:    return "Memory allocation failed";
        case ERR_DUPLICATE: return "Duplicate record";
        case ERR_NOT_FOUND: return "Record not found";
        case ERR_INVALID:   return "Invalid data";
        case ERR_FILE:      return "File access error";
    }
    return "Unknown error";
}

/* ======================================================================
 * List lifetime
 * ==================================================================== */

void list_init(StudentList *list) {
    list->items = NULL;
    list->count = 0;
    list->capacity = 0;
}

/* Free every student's course array, then the student array itself. */
void list_free(StudentList *list) {
    for (int i = 0; i < list->count; i++) {
        free(list->items[i].courses);
        list->items[i].courses = NULL;
    }
    free(list->items);
    list_init(list);
}

/* Grow the student array (doubling) so at least one more record fits. */
static Status list_reserve_one(StudentList *list) {
    if (list->count < list->capacity) return OK;

    int newCap = list->capacity == 0 ? 4 : list->capacity * 2;
    Student *tmp;
    if (list->items == NULL)
        tmp = malloc((size_t)newCap * sizeof *tmp);
    else
        tmp = realloc(list->items, (size_t)newCap * sizeof *tmp);
    if (tmp == NULL) return ERR_MEMORY;     /* old block is still valid */

    list->items = tmp;
    list->capacity = newCap;
    return OK;
}

/* Shrink the array after deletions so memory follows the record count. */
static void list_shrink(StudentList *list) {
    if (list->count == 0) {
        free(list->items);
        list->items = NULL;
        list->capacity = 0;
        return;
    }
    if (list->count <= list->capacity / 4) {
        int newCap = list->capacity / 2;
        Student *tmp = realloc(list->items, (size_t)newCap * sizeof *tmp);
        if (tmp != NULL) {                 /* on failure keep the larger block */
            list->items = tmp;
            list->capacity = newCap;
        }
    }
}

/* ======================================================================
 * Student CRUD
 * ==================================================================== */

int student_index_by_id(const StudentList *list, int id) {
    return search_by_id(list, id);
}

Student *student_find_by_id(StudentList *list, int id) {
    int idx = search_by_id(list, id);
    return idx >= 0 ? &list->items[idx] : NULL;
}

/* Copy src into the list. Courses (if any) are deep-copied. */
Status student_register(StudentList *list, const Student *src) {
    if (src->id <= 0 || src->year < 1 || src->year > 7 ||
        !is_valid_text(src->firstName) || !is_valid_text(src->lastName) ||
        !is_valid_text(src->programme))
        return ERR_INVALID;
    if (search_by_id(list, src->id) >= 0)
        return ERR_DUPLICATE;

    Status st = list_reserve_one(list);
    if (st != OK) return st;

    Student *dst = &list->items[list->count];
    *dst = *src;
    dst->courses = NULL;
    dst->numCourses = 0;

    for (int i = 0; i < src->numCourses; i++) {
        st = course_add(dst, &src->courses[i]);
        if (st != OK) {
            free(dst->courses);
            return st;
        }
    }
    list->count++;
    return OK;
}

/* Remove a student, closing the gap and shrinking the array. */
Status student_delete(StudentList *list, int id) {
    int idx = search_by_id(list, id);
    if (idx < 0) return ERR_NOT_FOUND;

    free(list->items[idx].courses);
    for (int i = idx; i < list->count - 1; i++)
        list->items[i] = list->items[i + 1];
    list->count--;
    list_shrink(list);
    return OK;
}

/* ======================================================================
 * Course records
 * ==================================================================== */

int course_is_valid(const Course *c) {
    return is_valid_text(c->code) && is_valid_text(c->name) &&
           c->maxMarks > 0 && c->marks >= 0 && c->marks <= c->maxMarks;
}

Course *course_find(Student *s, const char *code) {
    for (int i = 0; i < s->numCourses; i++)
        if (str_icmp(s->courses[i].code, code) == 0)
            return &s->courses[i];
    return NULL;
}

/* Append a course, growing the student's course array by one. */
Status course_add(Student *s, const Course *c) {
    if (!course_is_valid(c)) return ERR_INVALID;
    if (course_find(s, c->code) != NULL) return ERR_DUPLICATE;

    size_t newSize = (size_t)(s->numCourses + 1) * sizeof(Course);
    Course *tmp = s->courses == NULL ? malloc(newSize) : realloc(s->courses, newSize);
    if (tmp == NULL) return ERR_MEMORY;

    s->courses = tmp;
    s->courses[s->numCourses] = *c;
    s->numCourses++;
    return OK;
}

Status course_update_marks(Student *s, const char *code, double marks) {
    Course *c = course_find(s, code);
    if (c == NULL) return ERR_NOT_FOUND;
    if (marks < 0 || marks > c->maxMarks) return ERR_INVALID;
    c->marks = marks;
    return OK;
}

/* ======================================================================
 * Calculations
 * ==================================================================== */

double course_percent(const Course *c) {
    return c->maxMarks > 0 ? (c->marks / c->maxMarks) * 100.0 : 0.0;
}

int course_passed(const Course *c) {
    return course_percent(c) >= PASS_PERCENT;
}

/* Overall average = total marks obtained / total maximum marks * 100.
 * Returns 0 (and leaves *out untouched) when the student has no courses,
 * which avoids a division by zero. */
int student_average(const Student *s, double *out) {
    double obtained = 0, maximum = 0;
    for (int i = 0; i < s->numCourses; i++) {
        obtained += s->courses[i].marks;
        maximum  += s->courses[i].maxMarks;
    }
    if (s->numCourses == 0 || maximum <= 0) return 0;
    *out = (obtained / maximum) * 100.0;
    return 1;
}

/* ======================================================================
 * Display
 * ==================================================================== */

void display_student_row_header(void) {
    printf("%-8s %-15s %-15s %-25s %-4s %-7s %-8s\n",
           "ID", "First name", "Last name", "Programme", "Year", "Courses", "Average");
    printf("------------------------------------------------------------------------------------------\n");
}

void display_student_row(const Student *s) {
    double avg;
    char avgText[16];
    if (student_average(s, &avg)) snprintf(avgText, sizeof avgText, "%.2f%%", avg);
    else snprintf(avgText, sizeof avgText, "N/A");
    printf("%-8d %-15.15s %-15.15s %-25.25s %-4d %-7d %-8s\n",
           s->id, s->firstName, s->lastName, s->programme, s->year, s->numCourses, avgText);
}

void display_all_students(const StudentList *list) {
    if (list->count == 0) {
        printf("No students registered.\n");
        return;
    }
    display_student_row_header();
    for (const Student *p = list->items; p < list->items + list->count; p++)
        display_student_row(p);
    printf("Total: %d student(s)\n", list->count);
}

void display_student_details(const Student *s) {
    printf("\nStudent ID  : %d\n", s->id);
    printf("Name        : %s %s\n", s->firstName, s->lastName);
    printf("Programme   : %s\n", s->programme);
    printf("Year        : %d\n", s->year);
    printf("Courses     : %d\n", s->numCourses);
    if (s->numCourses > 0) {
        printf("\n  %-10s %-30s %8s %8s %8s %-6s\n", "Code", "Course", "Marks", "Max", "%", "Result");
        for (int i = 0; i < s->numCourses; i++) {
            const Course *c = &s->courses[i];
            printf("  %-10s %-30.30s %8.2f %8.2f %7.2f%% %-6s\n", c->code, c->name,
                   c->marks, c->maxMarks, course_percent(c), course_passed(c) ? "PASS" : "FAIL");
        }
    }
}

void display_performance(const Student *s) {
    display_student_details(s);
    double avg;
    if (!student_average(s, &avg)) {
        printf("\nNo courses registered - average cannot be calculated.\n");
        return;
    }
    int passed = 0;
    for (int i = 0; i < s->numCourses; i++) passed += course_passed(&s->courses[i]);
    printf("\nOverall average : %.2f%%\n", avg);
    printf("Courses passed  : %d of %d\n", passed, s->numCourses);
    printf("Overall result  : %s\n", avg >= PASS_PERCENT ? "PASS" : "FAIL");
}

/* ======================================================================
 * Manual searching (linear search)
 * ==================================================================== */

int search_by_id(const StudentList *list, int id) {
    for (int i = 0; i < list->count; i++)
        if (list->items[i].id == id) return i;
    return -1;
}

/* Collect indices of students whose first or last name contains `name`. */
int search_by_name(const StudentList *list, const char *name, int *matches, int maxMatches) {
    int found = 0;
    for (int i = 0; i < list->count && found < maxMatches; i++) {
        const Student *s = &list->items[i];
        if (str_icontains(s->firstName, name) || str_icontains(s->lastName, name))
            matches[found++] = i;
    }
    return found;
}

int search_by_programme(const StudentList *list, const char *programme, int *matches, int maxMatches) {
    int found = 0;
    for (int i = 0; i < list->count && found < maxMatches; i++)
        if (str_icontains(list->items[i].programme, programme))
            matches[found++] = i;
    return found;
}

/* ======================================================================
 * Manual sorting (insertion sort, stable, driven by a comparator)
 * ==================================================================== */

int cmp_by_id(const Student *a, const Student *b) {
    return (a->id > b->id) - (a->id < b->id);
}

int cmp_by_name(const Student *a, const Student *b) {
    int r = str_icmp(a->lastName, b->lastName);
    return r != 0 ? r : str_icmp(a->firstName, b->firstName);
}

/* Students without courses sort before everyone else. */
int cmp_by_average(const Student *a, const Student *b) {
    double av = -1, bv = -1;
    student_average(a, &av);
    student_average(b, &bv);
    return (av > bv) - (av < bv);
}

int cmp_by_programme(const Student *a, const Student *b) {
    int r = str_icmp(a->programme, b->programme);
    return r != 0 ? r : cmp_by_name(a, b);
}

void sort_students(StudentList *list, StudentCompare cmp, int descending) {
    for (int i = 1; i < list->count; i++) {
        Student key = list->items[i];
        int j = i - 1;
        while (j >= 0) {
            int r = cmp(&list->items[j], &key);
            if (descending) r = -r;
            if (r <= 0) break;
            list->items[j + 1] = list->items[j];
            j--;
        }
        list->items[j + 1] = key;
    }
}

/* ======================================================================
 * Academic performance report
 * ==================================================================== */

/* Aggregate used for per-course and per-programme statistics. */
typedef struct {
    char   key[COURSE_NAME_LEN + CODE_LEN + 4];
    double sumPercent;
    int    count;
} Tally;

/* Find or append `key` in a dynamic tally array. Returns NULL on OOM. */
static Tally *tally_get(Tally **arr, int *n, const char *key) {
    for (int i = 0; i < *n; i++)
        if (str_icmp((*arr)[i].key, key) == 0) return &(*arr)[i];
    Tally *tmp = realloc(*arr, (size_t)(*n + 1) * sizeof **arr);
    if (tmp == NULL) return NULL;
    *arr = tmp;
    Tally *t = &(*arr)[(*n)++];
    snprintf(t->key, sizeof t->key, "%s", key);
    t->sumPercent = 0;
    t->count = 0;
    return t;
}

void generate_report(const StudentList *list) {
    printf("\n================ ACADEMIC PERFORMANCE REPORT ================\n");
    if (list->count == 0) {
        printf("No students registered - nothing to report.\n");
        return;
    }

    int totalCourses = 0, withCourses = 0, passing = 0, failing = 0, noCourses = 0;
    int coursePasses = 0, courseFails = 0;
    double sumAvg = 0;
    const Student *best = NULL, *worst = NULL;
    double bestAvg = 0, worstAvg = 0;
    Tally *courses = NULL, *programmes = NULL;
    int nCourses = 0, nProgrammes = 0, oom = 0;

    for (const Student *s = list->items; s < list->items + list->count; s++) {
        totalCourses += s->numCourses;

        Tally *p = tally_get(&programmes, &nProgrammes, s->programme);
        if (p) p->count++; else oom = 1;

        double avg;
        if (!student_average(s, &avg)) { noCourses++; continue; }
        withCourses++;
        sumAvg += avg;
        if (avg >= PASS_PERCENT) passing++; else failing++;
        if (best == NULL || avg > bestAvg)  { best = s;  bestAvg = avg; }
        if (worst == NULL || avg < worstAvg) { worst = s; worstAvg = avg; }

        for (int i = 0; i < s->numCourses; i++) {
            const Course *c = &s->courses[i];
            char key[sizeof ((Tally *)0)->key];
            snprintf(key, sizeof key, "%s - %s", c->code, c->name);
            Tally *t = tally_get(&courses, &nCourses, key);
            if (t) { t->sumPercent += course_percent(c); t->count++; } else oom = 1;
            if (course_passed(c)) coursePasses++; else courseFails++;
        }
    }

    printf("Total registered students       : %d\n", list->count);
    printf("Total course registrations      : %d\n", totalCourses);
    if (withCourses > 0) {
        printf("Overall average performance     : %.2f%%\n", sumAvg / withCourses);
        printf("Highest average                 : %.2f%% (%d - %s %s)\n",
               bestAvg, best->id, best->firstName, best->lastName);
        printf("Lowest average                  : %.2f%% (%d - %s %s)\n",
               worstAvg, worst->id, worst->firstName, worst->lastName);
    } else {
        printf("Overall average performance     : N/A (no course records)\n");
    }
    printf("Students passing (avg >= %.0f%%) : %d\n", PASS_PERCENT, passing);
    printf("Students failing (avg <  %.0f%%) : %d\n", PASS_PERCENT, failing);
    if (noCourses > 0)
        printf("Students with no courses        : %d (excluded from averages)\n", noCourses);
    printf("Course results passed / failed  : %d / %d\n", coursePasses, courseFails);

    if (nCourses > 0) {
        printf("\nAverage performance per course:\n");
        printf("  %-45s %8s %9s\n", "Course", "Students", "Average");
        for (int i = 0; i < nCourses; i++)
            printf("  %-45.45s %8d %8.2f%%\n", courses[i].key, courses[i].count,
                   courses[i].sumPercent / courses[i].count);
    }

    printf("\nStudents per programme:\n");
    for (int i = 0; i < nProgrammes; i++)
        printf("  %-45.45s %d\n", programmes[i].key, programmes[i].count);

    if (oom) printf("\nWARNING: memory allocation failed - some statistics may be incomplete.\n");
    printf("=============================================================\n");

    free(courses);
    free(programmes);
}

/* ======================================================================
 * File persistence
 *
 * Text format, one record per line, '|' separated:
 *   S|id|first|last|programme|year|numCourses
 *   C|code|name|marks|maxMarks      (numCourses lines follow each S line)
 * ==================================================================== */

Status save_records(const StudentList *list, const char *path) {
    /* Write to a temp file first so a failure never destroys old data. */
    char tmpPath[512];
    snprintf(tmpPath, sizeof tmpPath, "%s.tmp", path);

    FILE *fp = fopen(tmpPath, "w");
    if (fp == NULL) {
        fprintf(stderr, "Cannot open '%s' for writing: %s\n", tmpPath, strerror(errno));
        return ERR_FILE;
    }
    for (int i = 0; i < list->count; i++) {
        const Student *s = &list->items[i];
        fprintf(fp, "S|%d|%s|%s|%s|%d|%d\n", s->id, s->firstName, s->lastName,
                s->programme, s->year, s->numCourses);
        for (int j = 0; j < s->numCourses; j++) {
            const Course *c = &s->courses[j];
            fprintf(fp, "C|%s|%s|%.2f|%.2f\n", c->code, c->name, c->marks, c->maxMarks);
        }
    }
    if (ferror(fp) | fclose(fp)) {
        fprintf(stderr, "Error while writing '%s'.\n", tmpPath);
        remove(tmpPath);
        return ERR_FILE;
    }
    if (rename(tmpPath, path) != 0) {
        fprintf(stderr, "Cannot replace '%s': %s\n", path, strerror(errno));
        remove(tmpPath);
        return ERR_FILE;
    }
    return OK;
}

/* Copy the next '|' separated field from *cursor into dst. */
static int next_field(char **cursor, char *dst, size_t size) {
    if (*cursor == NULL) return 0;
    char *sep = strchr(*cursor, '|');
    size_t len = sep ? (size_t)(sep - *cursor) : strlen(*cursor);
    if (len >= size) len = size - 1;
    memcpy(dst, *cursor, len);
    dst[len] = '\0';
    *cursor = sep ? sep + 1 : NULL;
    return 1;
}

/* Load records, rebuilding every dynamic array. A missing file is not an
 * error (first run). Malformed lines are reported and skipped. */
Status load_records(StudentList *list, const char *path) {
    FILE *fp = fopen(path, "r");
    if (fp == NULL) {
        if (errno == ENOENT) return ERR_NOT_FOUND;
        fprintf(stderr, "Cannot open '%s': %s\n", path, strerror(errno));
        return ERR_FILE;
    }

    char line[512];
    int lineNo = 0, skipped = 0;
    Student *current = NULL;        /* student that subsequent C lines belong to */

    while (fgets(line, sizeof line, fp)) {
        lineNo++;
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '\0') continue;

        char *cur = line + 2;
        char f[6][PROGRAMME_LEN];

        if (line[0] == 'S' && line[1] == '|') {
            Student s = {0};
            for (int k = 0; k < 6; k++) next_field(&cur, f[k], sizeof f[k]);
            s.id = atoi(f[0]);
            copy_text(s.firstName, sizeof s.firstName, f[1]);
            copy_text(s.lastName, sizeof s.lastName, f[2]);
            copy_text(s.programme, sizeof s.programme, f[3]);
            s.year = atoi(f[4]);
            Status st = student_register(list, &s);
            if (st == ERR_MEMORY) { fclose(fp); return ERR_MEMORY; }
            if (st != OK) {
                fprintf(stderr, "Line %d: skipped student (%s)\n", lineNo, status_message(st));
                current = NULL; skipped++;
                continue;
            }
            current = &list->items[list->count - 1];
        } else if (line[0] == 'C' && line[1] == '|' && current != NULL) {
            Course c = {0};
            for (int k = 0; k < 4; k++) next_field(&cur, f[k], sizeof f[k]);
            copy_text(c.code, sizeof c.code, f[0]);
            copy_text(c.name, sizeof c.name, f[1]);
            c.marks = atof(f[2]);
            c.maxMarks = atof(f[3]);
            Status st = course_add(current, &c);
            if (st == ERR_MEMORY) { fclose(fp); return ERR_MEMORY; }
            if (st != OK) {
                fprintf(stderr, "Line %d: skipped course (%s)\n", lineNo, status_message(st));
                skipped++;
            }
        } else {
            fprintf(stderr, "Line %d: unrecognised record skipped\n", lineNo);
            skipped++;
        }
    }

    int readError = ferror(fp);
    fclose(fp);
    if (readError) return ERR_FILE;
    if (skipped) fprintf(stderr, "%d malformed line(s) were skipped.\n", skipped);
    return OK;
}
