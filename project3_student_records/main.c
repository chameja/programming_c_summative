/*
 * main.c - menu-driven interface and input validation for the
 *          Student Academic Records and Performance Analytics System.
 *
 * Build: make        Run: ./student_records [datafile]
 */
#include "student.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ======================================================================
 * Input validation helpers
 * ==================================================================== */

/* Read one line into buf (without newline). Returns 0 on EOF. Any input
 * longer than the buffer is discarded so it cannot spill into the next
 * prompt. */
static int read_line(const char *prompt, char *buf, size_t size) {
    if (prompt) printf("%s", prompt);
    fflush(stdout);
    if (fgets(buf, (int)size, stdin) == NULL) return 0;
    size_t len = strcspn(buf, "\n");
    if (buf[len] != '\n' && !feof(stdin)) {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {}
    }
    buf[len] = '\0';
    return 1;
}

/* Exit cleanly if stdin closes while we are waiting for input. */
static void require_input(int ok) {
    if (!ok) {
        printf("\nEnd of input - exiting.\n");
        exit(EXIT_SUCCESS);
    }
}

/* Prompt until a whole number in [min, max] is entered. */
static int read_int(const char *prompt, int min, int max) {
    char buf[64];
    for (;;) {
        require_input(read_line(prompt, buf, sizeof buf));
        char *end;
        long v = strtol(buf, &end, 10);
        while (*end == ' ') end++;
        if (end != buf && *end == '\0' && v >= min && v <= max) return (int)v;
        printf("  Invalid input. Enter a whole number between %d and %d.\n", min, max);
    }
}

/* Prompt until a number in [min, max] is entered. */
static double read_double(const char *prompt, double min, double max) {
    char buf[64];
    for (;;) {
        require_input(read_line(prompt, buf, sizeof buf));
        char *end;
        double v = strtod(buf, &end);
        while (*end == ' ') end++;
        if (end != buf && *end == '\0' && v >= min && v <= max) return v;
        printf("  Invalid input. Enter a number between %.2f and %.2f.\n", min, max);
    }
}

/* Prompt until non-empty text without '|' is entered. If allowEmpty is
 * set, an empty line returns 0 so the caller can keep the old value. */
static int read_text(const char *prompt, char *buf, size_t size, int allowEmpty) {
    for (;;) {
        require_input(read_line(prompt, buf, size));
        if (allowEmpty && buf[0] == '\0') return 0;
        if (is_valid_text(buf)) return 1;
        printf("  Invalid input. Text must not be empty or contain '|'.\n");
    }
}

static int confirm(const char *prompt) {
    char buf[16];
    require_input(read_line(prompt, buf, sizeof buf));
    return buf[0] == 'y' || buf[0] == 'Y';
}

/* Ask for an ID and return the matching student, or NULL with a message. */
static Student *prompt_existing_student(StudentList *list) {
    if (list->count == 0) {
        printf("No students registered.\n");
        return NULL;
    }
    int id = read_int("Enter student ID: ", 1, 99999999);
    Student *s = student_find_by_id(list, id);
    if (s == NULL) printf("Error: no student with ID %d exists.\n", id);
    return s;
}

/* Fill a Course from user input. */
static void prompt_course(Course *c, const Student *owner) {
    for (;;) {
        read_text("Course code: ", c->code, sizeof c->code, 0);
        int dup = 0;
        for (int i = 0; i < owner->numCourses; i++)
            if (str_icmp(owner->courses[i].code, c->code) == 0) dup = 1;
        if (!dup) break;
        printf("  This student is already registered for %s.\n", c->code);
    }
    read_text("Course name: ", c->name, sizeof c->name, 0);
    c->maxMarks = read_double("Maximum marks (1-1000): ", 1, 1000);
    c->marks = read_double("Marks obtained: ", 0, c->maxMarks);
}

/* ======================================================================
 * Menu actions
 * ==================================================================== */

static void action_register(StudentList *list) {
    Student s = {0};
    printf("\n--- Register New Student ---\n");
    for (;;) {
        s.id = read_int("Student ID (1-99999999): ", 1, 99999999);
        if (student_index_by_id(list, s.id) < 0) break;
        printf("  Error: student ID %d already exists.\n", s.id);
    }
    read_text("First name: ", s.firstName, sizeof s.firstName, 0);
    read_text("Last name: ", s.lastName, sizeof s.lastName, 0);
    read_text("Programme of study: ", s.programme, sizeof s.programme, 0);
    s.year = read_int("Year of study (1-7): ", 1, 7);

    Status st = student_register(list, &s);
    if (st != OK) {
        printf("Error: could not register student (%s).\n", status_message(st));
        return;
    }
    printf("Student %d registered successfully.\n", s.id);

    Student *added = student_find_by_id(list, s.id);
    int n = read_int("How many courses to add now? (0-20): ", 0, 20);
    for (int i = 0; i < n; i++) {
        Course c = {0};
        printf("Course %d of %d\n", i + 1, n);
        prompt_course(&c, added);
        st = course_add(added, &c);
        if (st != OK) printf("Error: course not added (%s).\n", status_message(st));
    }
}

static void action_view(StudentList *list) {
    Student *s = prompt_existing_student(list);
    if (s) display_student_details(s);
}

static void action_update(StudentList *list) {
    Student *s = prompt_existing_student(list);
    if (s == NULL) return;
    char buf[PROGRAMME_LEN];
    printf("Press Enter to keep the current value.\n");

    printf("First name [%s]: ", s->firstName);
    if (read_text(NULL, buf, sizeof s->firstName, 1)) copy_text(s->firstName, sizeof s->firstName, buf);
    printf("Last name [%s]: ", s->lastName);
    if (read_text(NULL, buf, sizeof s->lastName, 1)) copy_text(s->lastName, sizeof s->lastName, buf);
    printf("Programme [%s]: ", s->programme);
    if (read_text(NULL, buf, sizeof s->programme, 1)) copy_text(s->programme, sizeof s->programme, buf);
    if (confirm("Change year of study? (y/N): "))
        s->year = read_int("Year of study (1-7): ", 1, 7);
    printf("Student %d updated.\n", s->id);
}

static void action_delete(StudentList *list) {
    Student *s = prompt_existing_student(list);
    if (s == NULL) return;
    int id = s->id;
    printf("Delete %d - %s %s and all course records? ", id, s->firstName, s->lastName);
    if (!confirm("(y/N): ")) {
        printf("Deletion cancelled.\n");
        return;
    }
    Status st = student_delete(list, id);
    printf(st == OK ? "Student %d deleted.\n" : "Error: could not delete %d.\n", id);
}

static void action_add_course(StudentList *list) {
    Student *s = prompt_existing_student(list);
    if (s == NULL) return;
    Course c = {0};
    prompt_course(&c, s);
    Status st = course_add(s, &c);
    if (st == OK) printf("Course %s added to student %d.\n", c.code, s->id);
    else printf("Error: course not added (%s).\n", status_message(st));
}

static void action_update_marks(StudentList *list) {
    Student *s = prompt_existing_student(list);
    if (s == NULL) return;
    if (s->numCourses == 0) {
        printf("Student %d has no registered courses.\n", s->id);
        return;
    }
    display_student_details(s);
    char code[CODE_LEN];
    read_text("\nCourse code to update: ", code, sizeof code, 0);
    Course *c = course_find(s, code);
    if (c == NULL) {
        printf("Error: student %d is not registered for %s.\n", s->id, code);
        return;
    }
    printf("Current marks: %.2f / %.2f\n", c->marks, c->maxMarks);
    double marks = read_double("New marks: ", 0, c->maxMarks);
    Status st = course_update_marks(s, code, marks);
    if (st == OK) printf("Marks updated.\n");
    else printf("Error: %s.\n", status_message(st));
}

static void action_performance(StudentList *list) {
    Student *s = prompt_existing_student(list);
    if (s) display_performance(s);
}

static void print_matches(const StudentList *list, const int *idx, int n) {
    if (n == 0) {
        printf("No matching students found.\n");
        return;
    }
    display_student_row_header();
    for (int i = 0; i < n; i++) display_student_row(&list->items[idx[i]]);
    printf("%d match(es) found.\n", n);
}

static void action_search(StudentList *list) {
    if (list->count == 0) {
        printf("No students registered.\n");
        return;
    }
    printf("\nSearch by:\n 1. Student ID\n 2. First or last name\n 3. Programme of study\n");
    int choice = read_int("Choice: ", 1, 3);

    int *matches = malloc((size_t)list->count * sizeof *matches);
    if (matches == NULL) {
        printf("Error: memory allocation failed.\n");
        return;
    }
    char text[PROGRAMME_LEN];
    int n = 0;
    if (choice == 1) {
        int id = read_int("Student ID: ", 1, 99999999);
        int idx = search_by_id(list, id);
        if (idx >= 0) matches[n++] = idx;
    } else if (choice == 2) {
        read_text("Name (or part of it): ", text, sizeof text, 0);
        n = search_by_name(list, text, matches, list->count);
    } else {
        read_text("Programme (or part of it): ", text, sizeof text, 0);
        n = search_by_programme(list, text, matches, list->count);
    }
    print_matches(list, matches, n);
    free(matches);
}

static void action_sort(StudentList *list) {
    if (list->count < 2) {
        printf("Need at least two students to sort.\n");
        return;
    }
    /* Table of function pointers selected at runtime. */
    static const struct { const char *label; StudentCompare cmp; } options[] = {
        { "Student ID",              cmp_by_id },
        { "Name (alphabetical)",     cmp_by_name },
        { "Overall academic average", cmp_by_average },
        { "Programme of study",      cmp_by_programme },
    };
    printf("\nSort by:\n");
    for (int i = 0; i < 4; i++) printf(" %d. %s\n", i + 1, options[i].label);
    int choice = read_int("Choice: ", 1, 4);
    int desc = read_int("Order: 1. Ascending  2. Descending: ", 1, 2) == 2;

    sort_students(list, options[choice - 1].cmp, desc);
    printf("Sorted by %s (%s).\n", options[choice - 1].label, desc ? "descending" : "ascending");
    display_all_students(list);
}

static void action_save(const StudentList *list, const char *path) {
    Status st = save_records(list, path);
    if (st == OK) printf("%d record(s) saved to '%s'.\n", list->count, path);
    else printf("Error: records were not saved (%s).\n", status_message(st));
}

/* ======================================================================
 * Main menu
 * ==================================================================== */

static void print_menu(void) {
    printf("\n===== STUDENT ACADEMIC RECORDS SYSTEM =====\n");
    printf(" 1. Register new student\n");
    printf(" 2. Display all students\n");
    printf(" 3. View student details\n");
    printf(" 4. Update student information\n");
    printf(" 5. Delete student\n");
    printf(" 6. Add course to student\n");
    printf(" 7. Update course marks\n");
    printf(" 8. Display student academic performance\n");
    printf(" 9. Search students\n");
    printf("10. Sort students\n");
    printf("11. Generate academic report\n");
    printf("12. Save records\n");
    printf(" 0. Exit\n");
}

int main(int argc, char *argv[]) {
    const char *dataFile = argc > 1 ? argv[1] : DEFAULT_DATA_FILE;
    StudentList list;
    list_init(&list);

    Status st = load_records(&list, dataFile);
    if (st == OK)
        printf("Loaded %d student record(s) from '%s'.\n", list.count, dataFile);
    else if (st == ERR_NOT_FOUND)
        printf("No data file '%s' found - starting with an empty record set.\n", dataFile);
    else {
        printf("Warning: could not load '%s' (%s).\n", dataFile, status_message(st));
        if (st == ERR_MEMORY) { list_free(&list); return EXIT_FAILURE; }
    }

    for (;;) {
        print_menu();
        int choice = read_int("Select an option: ", 0, 12);
        switch (choice) {
            case 1:  action_register(&list); break;
            case 2:  display_all_students(&list); break;
            case 3:  action_view(&list); break;
            case 4:  action_update(&list); break;
            case 5:  action_delete(&list); break;
            case 6:  action_add_course(&list); break;
            case 7:  action_update_marks(&list); break;
            case 8:  action_performance(&list); break;
            case 9:  action_search(&list); break;
            case 10: action_sort(&list); break;
            case 11: generate_report(&list); break;
            case 12: action_save(&list, dataFile); break;
            case 0:
                if (confirm("Save changes before exiting? (y/N): "))
                    action_save(&list, dataFile);
                list_free(&list);
                printf("Goodbye.\n");
                return EXIT_SUCCESS;
        }
    }
}
