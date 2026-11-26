# Project 3 – Student Academic Records and Performance Analytics System

```bash
make
./student_records              # uses students.txt (sample data included)
./student_records other.txt    # any data file
```

| File | Contents |
|------|----------|
| `student.h` | structures, status codes, function prototypes |
| `student.c` | memory management, CRUD, search, sort, analytics, file I/O |
| `main.c` | menu and validated user input |
| `students.txt` | sample records (5 students, including one with no courses) |

## Structures and relationships

```
StudentList { Student *items; int count; int capacity; }
      │ owns 0..n
      ▼
Student { id, firstName, lastName, programme, year, numCourses, Course *courses }
      │ owns 0..n
      ▼
Course { code, name, marks, maxMarks }
```

Each `Student` owns its own heap-allocated `Course` array, so every student can have a different number of courses.

## Pointer usage

- Every operation receives `StudentList *` or `Student *` and changes records in place.
- `student_find_by_id()` returns a pointer into the array. Callers then use that pointer to update details, add courses or change marks.
- Display and report loops step through the array with pointer arithmetic (`for (Student *p = items; p < items + count; p++)`).
- Sorting uses a function pointer, `StudentCompare`. Four comparators are chosen at runtime from a table in `main.c`.

## Dynamic memory

- **Students:** the first allocation uses `malloc()`. When the array is full, its capacity doubles with `realloc()`. After deletions it shrinks with `realloc()` once it is only ¼ full, and it is freed when it becomes empty.
- **Courses:** each added course grows the student's array by one (`malloc()` the first time, then `realloc()`).
- **Safe realloc:** the result goes into a temporary pointer, so on failure the original block stays valid and `ERR_MEMORY` is returned.
- **Freeing:** `student_delete()` frees the student's course array. `list_free()` frees every course array and then the student array, both at exit and when loading fails. AddressSanitizer runs found no leaks or invalid accesses.

## Searching and sorting

- **Search:** linear search by exact ID (`search_by_id`). Name and programme searches are case-insensitive substring matches (`search_by_name`, `search_by_programme`) and return every match.
- **Sort:** a hand-written insertion sort (`sort_students`), O(n²) and stable. It takes a comparator plus an ascending/descending flag:
  - by ID
  - by name (last name, then first name)
  - by overall average (students with no courses sort lowest)
  - by programme, then name

  `qsort()` is not used.

## File handling

The data file is plain text with `|` as the field separator:

```
S|id|first|last|programme|year|numCourses
C|code|name|marks|maxMarks        <- repeated for each course
```

- **Saving:** `save_records()` writes to `file.tmp` and then calls `rename()`, so a failed save never corrupts the existing data.
- **Loading:** `load_records()` rebuilds every dynamic array by calling `student_register()` and `course_add()`. Those functions validate each record, so invalid or duplicate lines are reported and skipped.
- **Missing file:** treated as a first run and starts with an empty list.
- **Other errors:** open and read failures are reported with `strerror(errno)`.

## Academic calculations

- **Course %** = `marks / maxMarks × 100`. A course is passed when it reaches **50%** or more.
- **Overall average** = `Σ marks / Σ maxMarks × 100`, so each course is weighted by its maximum marks. A student passes overall when the average is 50% or more.
- **No courses:** `student_average()` returns 0 and the average shows as `N/A`. These students are left out of the overall, highest, lowest and pass/fail figures, which prevents division by zero.
- **Report contents:**
  - totals for students and course registrations
  - the overall average, and the highest and lowest students
  - pass/fail counts for students and for courses
  - the average for each course, grouped by code and name
  - student counts for each programme

## Error handling and testing

- **Input:** every value is read as a whole line and parsed with `strtol` or `strtod`. Out-of-range values or trailing junk make the prompt repeat.
- **Text fields:** must not be empty and must not contain `|`, since that would corrupt the data file.
- **Validation:** duplicate student IDs and duplicate course codes per student are rejected. Marks must be between 0 and the maximum, the maximum must be above 0, and the year must be 1–7.
- **Missing records:** updating or deleting a non-existent ID gives a clear error. Deleting asks for confirmation.
- **End of input:** if stdin closes, the program exits cleanly.
- **Testing:** the full menu was tested with scripted input, covering invalid values, registration, adding courses, updating marks, all searches, all sorts, the report, deleting down to an empty list, and save/reload. Those runs were built with `-fsanitize=address,undefined`.
