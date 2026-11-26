# Project 5 – Multi-threaded Document Search and Analysis System

```bash
make
make run     # ./document_analyzer "IoT" samples/document1.txt samples/document2.txt samples/document3.txt
./document_analyzer "keyword" file1.txt file2.txt ...
```

Each report is written next to its input file as `<name>_report.txt`. The sample run produces `samples/document1_report.txt`, `samples/document2_report.txt` and `samples/document3_report.txt`. `document3.txt` contains no matches, to show the keyword-not-found case.

## Design

```c
typedef struct {
    int threadNum; const char *inputFile; const char *keyword; char reportFile[];  // input
    long totalLines, occurrences, matchingLines;                                  // results
    long *matchLineNumbers; size_t matchCount, matchCapacity;                     // dynamic
    pthread_t tid; int created; TaskStatus status; char error[];                  // state
} ThreadTask;
```

- `main` calls `init_thread_args()`, which uses `calloc()` to create one `ThreadTask` per file. If two inputs share a name, it adds the thread number to the report filename so they don't overwrite each other.
- `pthread_create(&task->tid, NULL, process_file, task)` starts one thread per file and passes that file's task as the argument.
- Each thread **only writes to its own `ThreadTask`** and its own report file. The main thread reads the results only after `pthread_join()`. Because nothing is shared while the threads run, **no mutexes are needed**. A ThreadSanitizer build (`-fsanitize=thread`) reported no data races.
- After all threads have been joined, `display_results()` prints the summary. The program exits with status 0 only if every file was processed successfully.

## Functions

| Function | Role |
|----------|------|
| `init_thread_args` | allocate and fill the task array, build report paths |
| `process_file` | thread entry point: analyse, then write the report, then print the status |
| `analyze_file` | reads lines with `getline()` (any line length), counts lines, occurrences and matching lines |
| `count_occurrences` | case-insensitive, non-overlapping keyword count for one line |
| `record_match_line` | adds a line number to a dynamic array that grows with `realloc()` |
| `generate_report` | writes the per-file report |
| `display_results` | prints the processing summary |
| `free_tasks` | frees the line-number arrays and the task array |

## Report contents

- timestamp and thread number
- input file and keyword
- total lines processed
- total keyword occurrences
- number of matching lines and their line numbers
- processing status, plus error details when something failed

## Error handling

- **Usage errors:** fewer than 2 arguments, or an empty keyword, prints a usage message.
- **Missing or unreadable input:** that thread reports the `strerror` reason and still writes a report marked *Failed*. The other threads carry on.
- **Read errors:** detected with `ferror()`.
- **Report errors:** a report that can't be created or written changes the status to *Failed (report file error)*.
- **Keyword not found:** reported as *Completed (keyword not found)*, which is not treated as an error.
- **Thread creation:** if `pthread_create` fails, the error is printed and that file is marked as failed. The program joins only the threads that were actually created (`created` flag), and checks the return value of each `pthread_join`.
- **Memory:** failure to allocate tasks or line-number storage is detected and reported.
