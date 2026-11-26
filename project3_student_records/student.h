/*
 * student.h - Student records system
 * A StudentList holds many Students. Each Student holds many Courses.
 */
#ifndef STUDENT_H
#define STUDENT_H

#include <stddef.h>

#define NAME_LEN        32
#define PROGRAMME_LEN   64
#define CODE_LEN        16
#define COURSE_NAME_LEN 64
#define PASS_PERCENT    50.0
#define DEFAULT_DATA_FILE "students.txt"

/* One course */
typedef struct {
    char   code[CODE_LEN];
    char   name[COURSE_NAME_LEN];
    double marks;
    double maxMarks;
} Course;

/* One student */
typedef struct {
    int     id;                     /* unique */
    char    firstName[NAME_LEN];
    char    lastName[NAME_LEN];
    char    programme[PROGRAMME_LEN];
    int     year;                   /* 1 to 7 */
    int     numCourses;
    Course *courses;                /* dynamic array */
} Student;

/* Dynamic array of students */
typedef struct {
    Student *items;
    int      count;
    int      capacity;
} StudentList;

/* Return codes */
typedef enum {
    OK = 0,
    ERR_MEMORY,
    ERR_DUPLICATE,
    ERR_NOT_FOUND,
    ERR_INVALID,
    ERR_FILE
} Status;

/* Compare function used for sorting */
typedef int (*StudentCompare)(const Student *a, const Student *b);

/* ---- list ---- */
void   list_init(StudentList *list);
void   list_free(StudentList *list);
const char *status_message(Status s);

/* ---- student CRUD ---- */
Status   student_register(StudentList *list, const Student *src);
Student *student_find_by_id(StudentList *list, int id);
int      student_index_by_id(const StudentList *list, int id);
Status   student_delete(StudentList *list, int id);

/* ---- courses ---- */
Status  course_add(Student *s, const Course *c);
Course *course_find(Student *s, const char *code);
Status  course_update_marks(Student *s, const char *code, double marks);
int     course_is_valid(const Course *c);

/* ---- calculations ---- */
int    student_average(const Student *s, double *out);   /* returns 0 if no courses */
int    course_passed(const Course *c);
double course_percent(const Course *c);

/* ---- display ---- */
void display_student_row_header(void);
void display_student_row(const Student *s);
void display_all_students(const StudentList *list);
void display_student_details(const Student *s);
void display_performance(const Student *s);

/* ---- search ---- */
int search_by_id(const StudentList *list, int id);
int search_by_name(const StudentList *list, const char *name, int *matches, int maxMatches);
int search_by_programme(const StudentList *list, const char *programme, int *matches, int maxMatches);

/* ---- sort ---- */
void sort_students(StudentList *list, StudentCompare cmp, int descending);
int  cmp_by_id(const Student *a, const Student *b);
int  cmp_by_name(const Student *a, const Student *b);
int  cmp_by_average(const Student *a, const Student *b);
int  cmp_by_programme(const Student *a, const Student *b);

/* ---- reports ---- */
void generate_report(const StudentList *list);

/* ---- files ---- */
Status save_records(const StudentList *list, const char *path);
Status load_records(StudentList *list, const char *path);

/* ---- helpers ---- */
int  is_valid_text(const char *s);
void copy_text(char *dst, size_t size, const char *src);
int  str_icontains(const char *haystack, const char *needle);
int  str_icmp(const char *a, const char *b);

#endif /* STUDENT_H */
