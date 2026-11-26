# Programming_C_Summative

**Due:** Nov 26 by 11:59pm | **Points:** 30 | **Submitting:** a file upload | **File Types:** pdf, doc, and docx | **Available:** Nov 17 at 12am – Nov 26 at 11:59pm

Source: https://alueducation.instructure.com/courses/3146/assignments/45662

## Assessment Outcomes

Students will be able to:

- Manipulate strings using C language
- Use function pointers properly in C language
- Design circuits and deploy the right program
- Implement multiple threads
- Manipulate file system using structures
- Write bash script that completes some tasks.

## Instructions

- The assessment projects will be completed on an individual basis
- The assessment will be graded out of 30pts
- Each student will do 10-15 minutes live demo
- Extension will not be granted once the due date has passed.
- All questions are compulsory
- Keep your github repo public until grades are published by the RO

---

## Project 1: Smart Occupancy Monitoring and Access Control System

### Project Description

Design and simulate a smart occupancy monitoring and access control system using Arduino in Tinkercad.

The system monitors the number of people inside a facility with a predefined maximum occupancy capacity. Two push buttons will simulate people entering and leaving the facility.

Whenever someone enters, the system increments the occupancy count by one. Whenever someone leaves, the system decrements the occupancy count by one.

An LCD screen displays the current number of people inside the facility and the remaining available capacity. Two LEDs indicate whether the facility has reached its maximum occupancy.

The controller should:

- Detect people entering and leaving using two dedicated push buttons.
- Increment the occupancy count whenever the entry button is pressed.
- Decrement the occupancy count whenever the exit button is pressed.
- Prevent occupancy from exceeding the maximum capacity.
- Prevent occupancy from becoming negative.
- Display the current number of people inside the facility on a 16x2 LCD.
- Display the remaining available capacity on the LCD.
- Illuminate the green LED when the facility has available capacity.
- Illuminate the red LED when the facility reaches its maximum occupancy.
- Use `millis()` for non-blocking button debouncing and periodic LCD updates.
- Use structures to organize occupancy information.
- Use pointers to access and modify occupancy records.
- Use dynamic memory allocation to store occupancy information.
- Display occupancy statistics, entry/exit events, and error messages through the Serial Monitor.
- Implement appropriate error handling for invalid entry and exit operations.
- Organize the source code into modular functions with meaningful names and documentation.

### Project Requirements

#### 1. Hardware components

| Component    | Quantity    | Purpose                                     |
|--------------|-------------|---------------------------------------------|
| Arduino Uno  | 1           | Main controller                             |
| Push button  | 2           | Simulate entry and exit                     |
| Green LED    | 1           | Indicate available capacity                 |
| Red LED      | 1           | Indicate full occupancy                     |
| 16x2 LCD     | 1           | Display occupancy statistics                |
| Resistors    | As required | LED current limiting and button connections |
| Breadboard   | 1           | Circuit assembly                            |
| Jumper wires | As required | Circuit connections                         |

#### 2. System operation

**Entry button**

- Every valid press increments the number of people inside by one.
- If the maximum capacity has been reached, further entry attempts must be rejected.
- The system must display an appropriate error message through the Serial Monitor.

**Exit button**

- Every valid press decrements the number of people inside by one.
- If the occupancy count is already zero, further exit attempts must be rejected.
- The system must display an appropriate error message through the Serial Monitor.

#### 3. LED indication

The system should operate according to the following conditions:

| Occupancy condition                       | Green LED | Red LED |
|-------------------------------------------|-----------|---------|
| 0 people inside                           | ON        | OFF     |
| People inside, but below maximum capacity | ON        | OFF     |
| Maximum capacity reached                  | OFF       | ON      |
| Entry attempted when full                 | OFF       | ON      |

#### 4. LCD display

The LCD should display the current occupancy and remaining capacity.

#### 5. Programming requirements

Students must demonstrate the following programming concepts:

| Concept                  | Expected implementation                                             |
|--------------------------|---------------------------------------------------------------------|
| Structures               | Define a structure for occupancy information                        |
| Pointers                 | Access and modify occupancy information through pointers            |
| Dynamic memory           | Allocate occupancy records using `malloc()` or `calloc()`           |
| Memory management        | Validate allocation and release memory using `free()` where appropriate |
| Functions                | Implement modular functions for entry, exit, display and status updates |
| Non-blocking programming | Use `millis()` instead of `delay()`                                 |
| Error handling           | Reject invalid entry and exit operations                            |
| Serial communication     | Report occupancy, available capacity and system events              |

---

## Project 2: Linux System Health and Resource Monitoring Manager

### Project Description

Develop an interactive Linux shell application that monitors system health and resource utilization. The application should collect information about CPU usage, memory utilization, disk space, running processes, and system uptime.

The application should allow users to monitor system resources, identify processes consuming excessive resources, inspect system logs, and generate system health reports.

The script should provide an interactive menu through which users can perform different monitoring and management operations. It should also maintain an activity log recording user actions, monitoring results, and detected system warnings.

The application should be designed to run on a Linux environment using standard Linux commands and shell scripting.

### Project Requirements

Your script should:

#### 1. Display system information

- Display the hostname, operating system information, kernel version, and system uptime.
- Display the current date and time.

#### 2. Monitor CPU utilization

- Display CPU usage information.
- Identify processes consuming significant CPU resources.
- Allow users to specify a CPU usage threshold for generating warnings.

#### 3. Monitor memory utilization

- Display total, used, and available memory.
- Calculate memory utilization as a percentage.
- Generate a warning when memory utilization exceeds a user-defined threshold.

#### 4. Monitor disk utilization

- Display available and used disk space for mounted filesystems.
- Identify filesystems approaching their storage capacity.
- Allow users to specify a disk utilization threshold.

#### 5. Process management

- Display currently running processes.
- Allow users to search for a process using its name or PID.
- Display relevant process information, including PID, CPU usage, and memory usage.
- Allow users to terminate a process after confirming the operation. The script must not terminate protected system processes or processes without appropriate permissions.

#### 6. System health reporting

- Generate a system health report containing CPU, memory, disk, and uptime information.
- Save reports in a user-selected directory.
- Include timestamps in generated reports.

#### 7. Activity logging

- Maintain a log file recording monitoring activities, warnings, report generation, and process management operations.
- Allow users to view the activity log.
- Allow users to clear the activity log after confirmation.

#### 8. Interactive menu

The application should provide the following menu options:

1. Display system information.
2. Monitor CPU utilization.
3. Monitor memory utilization.
4. Monitor disk utilization.
5. View and search running processes.
6. Terminate a process.
7. Generate a system health report.
8. View activity history.
9. Clear activity log.
10. Exit the application.

#### 9. Input validation and error handling

- Validate user menu selections.
- Validate CPU, memory, and disk utilization thresholds.
- Handle unavailable system commands or missing utilities gracefully.
- Handle invalid process IDs and unavailable processes.
- Handle insufficient permissions and inaccessible directories.
- Request confirmation before terminating processes or clearing logs.

#### 10. Code organization

- Implement reusable shell functions for each major operation.
- Use variables, conditional statements, loops, and appropriate command substitution.
- Include meaningful comments and error messages.
- Ensure the script executes without unnecessary repetition.

### Expected Deliverables

- Complete Linux shell script (`.sh`).
- Evidence of successful execution in a Linux terminal.
- Screenshots showing CPU, memory, and disk monitoring.
- Evidence of process searching and management.
- Sample generated system health report.
- Sample activity log.
- Brief technical documentation explaining the script's structure, commands used, functions, and error-handling mechanisms.

---

## Project 3: Student Academic Records and Performance Analytics System in C

### Project Description

Design and implement a Student Academic Records and Performance Analytics System using C programming. The system will maintain academic records for an unknown number of students. Each student will have a unique student ID, personal information, and academic performance records for multiple courses. The application should allow users to register students, manage their academic records, update course marks, search and sort student records, and generate academic performance reports. Student records should be stored dynamically in memory and saved to a file to ensure data persistence between program executions.

The application should provide a menu-driven interface and generate statistical reports to support academic performance monitoring and decision-making.

### Project Requirements

Your program should:

#### 1. Student record management

Store student information using structures, including:

- Student ID (unique identifier).
- First name.
- Last name.
- Programme of study.
- Year of study.
- Number of courses registered.
- Academic performance information for each course.

Each course record should contain:

- Course code.
- Course name.
- Marks obtained.
- Maximum marks.

Use appropriate structures to represent students and their associated course records.

#### 2. Dynamic memory management

- Manage an unknown number of student records using dynamic memory allocation.
- Use `malloc()` or `calloc()` to allocate memory for student records.
- Use `realloc()` when adding or removing student records.
- Use pointers to access and manipulate student and course records.
- Use `free()` to release dynamically allocated memory.
- Handle memory allocation failures appropriately.

#### 3. Student and academic record operations

Support the following operations:

- Register a new student.
- Display all registered students.
- View detailed information for a selected student.
- Update student information.
- Delete a student record.
- Add a course to a student's academic record.
- Update marks for a particular course.
- Display a student's academic performance.
- Prevent duplicate student IDs and validate course records.

#### 4. Manual searching

Implement manual searching algorithms to search for students using:

- Student ID.
- Student first or last name.
- Programme of study.

The search implementation should identify matching records and display the relevant student information.

#### 5. Manual sorting

Implement manual sorting algorithms to organize student records by:

- Student ID.
- Student name (alphabetically).
- Overall academic average.
- Programme of study.

Students should implement the sorting logic themselves rather than relying on built-in sorting functions such as `qsort()`.

#### 6. Academic performance analysis

Generate academic reports showing:

- Total number of registered students.
- Total number of courses registered across all students.
- Overall average academic performance.
- Student with the highest academic average.
- Student with the lowest academic average.
- Number of students passing and failing.
- Average performance per course.
- Number of students in each programme of study.

For this project, assume that a student passes a course when their mark is at least 50% of the maximum mark.

The overall student average should be calculated using the student's course marks and their corresponding maximum marks.

#### 7. File handling and data persistence

- Save student records and their associated course information to a file.
- Load previously saved records when the application starts.
- Support updating existing records and saving changes.
- Handle missing files and file access errors.
- Ensure that dynamically allocated records are reconstructed correctly when loading data.
- Students may use either text files or binary files.

#### 8. Input validation and error handling

Your program should:

- Validate student IDs and prevent duplicates.
- Validate marks to ensure they are within the allowed range.
- Validate course registration information.
- Handle attempts to update or delete non-existent student records.
- Handle invalid menu selections.
- Detect file access and memory allocation failures.
- Prevent invalid academic calculations, such as division by zero when a student has no registered courses.

#### 9. Code organization

Organize the program into reusable functions with meaningful names.

The implementation should include separate functions for:

- Registering students.
- Adding and updating course records.
- Displaying student information.
- Deleting student records.
- Searching for students.
- Sorting student records.
- Calculating academic averages.
- Generating academic reports.
- Saving records to files.
- Loading records from files.
- Validating user input.

The code should be clean, modular, well documented, and should use appropriate function parameters and return types.

### Expected Deliverables

- Complete C source code (`.c`).
- Header files (`.h`), where appropriate.
- Functional menu-driven application.
- Sample student records and academic data.
- Evidence demonstrating CRUD operations, searching, and sorting.
- Evidence of saving and loading records from files.
- Sample academic performance reports.
- Brief technical documentation explaining:
  - Structure definitions and relationships.
  - Pointer usage.
  - Dynamic memory allocation and deallocation.
  - Searching and sorting algorithms.
  - File handling implementation.
  - Academic performance calculations.
  - Error handling and testing.

---

## Project 4: Sales Transaction Processing and Analysis System in C

### Project Description

Develop a menu-driven C application that manages sales transactions for a small business. The application should allow users to record transactions, process sales data using different operations, search and sort transactions, and generate summary reports. The system should demonstrate the use of function pointers and callback functions to select and perform different sales-processing operations.

### 2. Functional Requirements

#### A. Sales Transaction Management

Each transaction should contain:

- Transaction ID (unique).
- Product name.
- Quantity sold.
- Unit price.
- Total transaction amount.
- Transaction date.

The system should support:

- Adding a new sales transaction.
- Displaying all recorded transactions.
- Updating an existing transaction.
- Deleting a transaction.
- Preventing duplicate transaction IDs.

#### B. Function Pointers

Use function pointers to allow users to select and execute different sales-processing operations at runtime.

The application should support operations such as:

- Calculate total revenue.
- Calculate average transaction value.
- Identify the highest-value transaction.
- Identify the lowest-value transaction.
- Calculate total units sold.

#### C. Callback Functions

Implement callback functions that can be passed to other functions to perform specific operations on transaction records.

For example:

- Filter transactions above a specified sales amount.
- Identify transactions involving a specified product.
- Count transactions that meet a given condition.
- Compare transactions when sorting by total amount.

The application should demonstrate that callback functions are passed as arguments and invoked by another function.

#### D. Dynamic Memory Allocation

- Use `malloc()` or `calloc()` to allocate memory for transaction records.
- Use `realloc()` when adding more transactions than the initially allocated capacity.
- Use pointers to access and manipulate transaction records.
- Use `free()` to release allocated memory.
- Handle memory allocation failures appropriately.

#### E. Searching and Sorting

Implement manual searching to find transactions by:

- Transaction ID.
- Product name.
- Transaction amount.

Implement manual sorting by:

- Transaction ID.
- Product name.
- Total transaction amount (ascending or descending).

Do not use the built-in `qsort()` function.

#### F. Sales Reports

Generate reports showing:

- Total number of transactions.
- Total revenue.
- Average transaction value.
- Highest and lowest transaction values.
- Total quantity of products sold.
- Revenue generated by a selected product.

#### G. File Handling

- Save transaction records to a file.
- Load previously saved transactions when the application starts.
- Handle file-opening, reading, and writing errors.
- Ensure that records remain available after the program terminates.

### 3. Suggested Menu

```
===== SALES TRANSACTION MANAGEMENT SYSTEM =====

1. Add New Transaction
2. Display All Transactions
3. Update Transaction
4. Delete Transaction
5. Process Sales Data
6. Filter Transactions (Callbacks)
7. Search Transactions
8. Sort Transactions
9. Generate Sales Report
10. Save Transactions
11. Load Transactions
0. Exit
```

### 4. Error Handling and Validation

The application should:

- Reject duplicate transaction IDs.
- Reject negative quantities and invalid prices.
- Handle searches for nonexistent transactions.
- Handle empty transaction records.
- Validate menu selections.
- Handle memory allocation failures.
- Handle file access errors.
- Avoid division by zero when calculating averages.

### 5. Deliverables

Students should submit:

- Complete C source code (`.c` and `.h` files, where appropriate).
- A working menu-driven application.
- Sample transaction records.
- Evidence demonstrating function pointer execution and callback processing.
- Evidence of searching, sorting, reporting, and file operations.
- Brief documentation explaining the program structure and how the required C concepts were implemented.

---

## Project 5: Multi-threaded Document Search and Analysis System in C

### Project Description

Develop a multi-threaded document search and analysis system in C using POSIX threads (pthreads). The application should search multiple text files concurrently, with each thread independently processing one input file. The user should provide a search keyword and multiple input files. Each thread will search its assigned file, identify matching lines, count keyword occurrences, and generate a separate report containing its findings. The system should demonstrate how multiple threads can execute independent file-processing tasks concurrently without requiring thread synchronization.

### Project Requirements

Your program should:

#### 1. Multi-threaded Processing

- Use POSIX threads (pthreads) to process multiple text files concurrently.
- Assign one thread to each input file.
- Pass the input filename and search keyword to the corresponding thread using a suitable data structure.
- Use `pthread_join()` to ensure all threads complete before the main program terminates.

#### 2. Document Searching and Analysis

For each input file, the assigned thread should:

- Count the total number of lines.
- Search for a user-specified keyword.
- Count the total occurrences of the keyword.
- Identify the line numbers containing the keyword.
- Count the number of lines containing at least one occurrence of the keyword.
- Support case-insensitive keyword searching.

#### 3. Report Generation

Each thread should generate a separate output file containing:

- The name of the input file.
- The search keyword.
- The total number of lines processed.
- The total number of keyword occurrences.
- The number of matching lines.
- The line numbers where matches were found.
- A processing status indicating whether the analysis was successful.

#### 4. Thread Status Monitoring

The main program should display the processing status of each thread on the terminal, including:

- Thread creation.
- File currently being processed.
- Successful completion.
- Errors encountered during processing.

#### 5. File Handling and Error Management

The program should:

- Handle invalid or missing input files gracefully.
- Handle output file creation and writing errors.
- Handle cases where the search keyword is not found.
- Handle thread creation failures.
- Ensure all successfully created threads are joined before the program terminates.

#### 6. Modular Programming

Organize the application into appropriate functions, such as:

- A function to initialize thread arguments.
- A function responsible for processing each file.
- A function to search for keywords and count occurrences.
- A function to generate analysis reports.
- A function to display processing results.

Use appropriate structures, pointers, and comments to make the implementation readable and maintainable.

**Suggested Program Execution:**

```
./document_analyzer "IoT" document1.txt document2.txt document3.txt
```

**Example terminal output:**

```
===== MULTI-THREADED DOCUMENT ANALYZER =====

Search Keyword: IoT
Number of Input Files: 3

[Thread 1] Processing document1.txt ...
[Thread 2] Processing document2.txt ...
[Thread 3] Processing document3.txt ...

[Thread 2] Successfully processed document2.txt
[Thread 1] Successfully processed document1.txt
[Thread 3] Successfully processed document3.txt

===== PROCESSING SUMMARY =====

document1.txt: Completed
document2.txt: Completed
document3.txt: Completed

All processing tasks completed.
Reports generated successfully.
```

Each thread should generate its own report, for example:

- `document1_report.txt`
- `document2_report.txt`
- `document3_report.txt`

---

## Rubric (Summative_Project_Rubric) — Total Points: 30

Each criterion is worth **5 pts**. Rating bands: Exemplary (5 to >4.0), Proficient (4 to >3.0), Developing (3 to >2.0*), Beginner (2 to >1.0*), Poor (1 to >0.0), Incorrect (0).

\* For Project 1, Developing is 3 to >1.75 and Beginner is 1.75 to >1.0.

### 1. Smart Occupancy Monitoring and Access Control System (5 pts)

- **Exemplary:** The system operates correctly under all test conditions. Entry and exit operations accurately update occupancy, and maximum and minimum capacity constraints are enforced. LEDs and LCD display the correct occupancy status. Structures, pointers, and dynamic memory are implemented effectively. Non-blocking programming using `millis()` is correctly applied for button debouncing and periodic updates. Serial Monitor provides informative statistics and error messages. The Tinkercad circuit is complete, and the code is modular, clean, and well documented.
- **Proficient:** The system functions correctly with only minor logic, timing, or display issues. Occupancy restrictions are mostly enforced. Structures, pointers, and dynamic memory are used appropriately. Non-blocking programming is implemented with minor issues. Serial monitoring, error handling, circuit simulation, and documentation are adequate but could be improved.
- **Developing:** The system demonstrates basic occupancy counting but contains noticeable errors in entry/exit operations, capacity validation, or LED/LCD indications. Limited or incomplete use of structures, pointers, dynamic memory, or non-blocking programming. Serial monitoring, error handling, circuit implementation, or documentation is partially complete.
- **Beginner:** The system is only partially functional. Occupancy counting is inconsistent, capacity restrictions are poorly implemented, and LED/LCD indications are unreliable. There is limited evidence of structures, pointers, dynamic memory, and non-blocking programming. Circuit simulation, documentation, and error handling are weak.
- **Poor:** The project does not meet the basic requirements. Major functionality is missing, occupancy management is incorrect, and there is little or no evidence of the required programming concepts, Tinkercad simulation, or appropriate documentation.
- **Incorrect:** No relevant submission or code provided.

### 2. Linux System Health and Resource Monitoring Manager (5 pts)

- **Exemplary:** The script successfully monitors CPU, memory, disk utilization, and system information. Process searching and management operate correctly, and system health reports are generated accurately. The interactive menu is complete and easy to use. Functions are modular, input validation is comprehensive, and error handling ensures reliable execution under different scenarios. Activity logging is accurate and informative. Code is clean, well organized, and documented.
- **Proficient:** The script performs most required monitoring and management operations with only minor issues. System information, resource monitoring, process management, and report generation work correctly, although some features or validations could be improved. Logging and menu operations are functional. Documentation is adequate and the code is reasonably organized.
- **Developing:** The script implements some required features but lacks complete functionality. CPU, memory, disk monitoring, process management, or report generation is incomplete or inconsistent. Limited error handling, input validation, or logging is provided. Code organization and documentation need improvement.
- **Beginner:** The script demonstrates basic shell scripting, but only a few required features work correctly. Menu navigation, system monitoring, or process management is incomplete. Error handling, logging, and documentation are minimal.
- **Poor:** The script fails to perform the basic system monitoring and management tasks. Core functionality, resource monitoring, or menu operations are missing or incorrect. Documentation is insufficient or absent.
- **Incorrect:** No relevant submission or a non-functional script is provided.

### 3. Student Academic Records and Performance Analytics System in C (5 pts)

- **Exemplary:** The program correctly implements all student and academic record management features using structures, pointers, dynamic memory, and file handling. CRUD operations, course management, manual searching, sorting, and academic performance analysis are accurate and efficient. Records are correctly saved and loaded. Input validation and error handling are comprehensive. Code is modular, memory-safe, and well documented.
- **Proficient:** The program implements all major features with only minor errors. Student and course management, file operations, searching, sorting, and academic reporting work correctly, although some areas could be improved. Structures, pointers, and dynamic memory are used appropriately. Documentation and validation are adequate.
- **Developing:** The program demonstrates the main functionality but has incomplete student or course management, reporting, or file handling. Search or sorting functions may contain errors or inefficiencies. Limited use of dynamic memory or pointers, input validation, and documentation is provided.
- **Beginner:** The program runs but only implements a few required features. Student record management, dynamic memory, file handling, or searching and sorting are incomplete or incorrect. Academic reports are limited. Error handling and documentation are minimal.
- **Poor:** The program fails to meet the basic project requirements. Core functionality such as student record management, academic performance analysis, file handling, or dynamic memory is missing or incorrect. Documentation is absent or insufficient.
- **Incorrect:** No relevant submission or a non-functional program is provided.

### 4. Sales Transaction Processing and Analysis System in C (5 pts)

- **Exemplary:** Implements a complete and reliable sales transaction system. Demonstrates correct and effective use of function pointers, callback functions, dynamic memory allocation, pointers, searching, sorting, and file handling. All major operations work correctly, with appropriate validation and error handling.
- **Proficient:** Implements most system requirements correctly. Demonstrates good understanding of function pointers, callbacks, dynamic memory allocation, and file handling, with minor implementation issues or incomplete functionality.
- **Developing:** Implements the basic transaction management functionality but demonstrates inconsistent use of function pointers, callbacks, or dynamic memory allocation. Some searching, sorting, reporting, or file operations may be incomplete.
- **Beginner:** Implements only a limited portion of the system. Demonstrates a basic understanding of some required C concepts but has significant gaps in functionality, program structure, or data management.
- **Poor:** Provides an incomplete or largely non-functional implementation. Shows very limited understanding of the required programming concepts.
- **Incorrect:** No meaningful implementation is submitted, or the submission does not address the assigned project.

### 5. Multi-threaded Document Search and Analysis System (5 pts)

- **Exemplary:** The program correctly searches and analyzes multiple text files concurrently using POSIX threads. Each thread independently processes its assigned file, accurately counts keyword occurrences, identifies matching lines, and generates a separate report. Thread management and error handling are comprehensive, and the code is modular, well organized, and clearly documented.
- **Proficient:** The program successfully processes multiple files using threads with only minor issues. Keyword searching and report generation are mostly correct. Thread management and basic error handling are implemented, and the code is adequately organized and documented.
- **Developing:** The program demonstrates multithreading but processes only some files correctly or contains logical errors in keyword searching and analysis. Report generation or file handling is incomplete. Error handling and documentation are limited.
- **Beginner:** The program creates threads but does not correctly process files concurrently or produce reliable search results and reports. File handling and error management are minimal. Documentation is incomplete.
- **Poor:** The program fails to implement multithreading correctly. Document searching and processing are largely incomplete or incorrect, and documentation is absent or insufficient.
- **Incorrect:** No relevant submission or a non-functional program is provided.

### 6. Presentation-Recording (5 pts)

- **Exemplary:** The presentation is clear, concise, and well-structured. The student thoroughly explains the project's objectives, design, implementation, and key programming concepts relevant to the assigned project. The solution is effectively demonstrated using working code, with all major functionalities operating correctly. The student clearly explains important implementation decisions, demonstrates appropriate error handling, and presents well-organized and documented code. The presenter communicates confidently, responds accurately to questions.
- **Proficient:** The presentation is mostly clear and well-structured, with minor gaps in explanations or demonstrations. The student explains the main project functionalities and relevant programming concepts, demonstrating a largely functional solution with only minor issues. Code organization and documentation are good, although some implementation decisions or technical details could be explained more thoroughly. The presenter communicates clearly and responds adequately to questions, but may demonstrate limited confidence or engagement.
- **Developing:** The presentation is somewhat clear but lacks structure or sufficient explanation of some important project components. The student demonstrates some project functionality but has notable errors, incomplete features, or difficulties explaining the implementation. Understanding of the relevant programming concepts is inconsistent, and code documentation is minimal or unclear. The presentation provides limited insight into problem-solving decisions, and responses to questions may lack clarity.
- **Beginner:** The presentation is unclear or incomplete, with significant gaps in explaining the project's objectives, implementation, and required programming concepts. The demonstrated solution is only partially functional, with several missing or incorrectly implemented features. The code lacks proper organization or documentation, and the student struggles to explain how the solution works. Communication is weak, with limited ability to respond to questions or engage the audience.
- **Poor:** The presentation is disorganized, irrelevant, or provides little meaningful explanation of the assigned project. The solution is largely non-functional or cannot be demonstrated effectively. The student shows very limited understanding of the implementation and relevant programming concepts. Code documentation and explanations are absent or insufficient, and the presenter fails to communicate the work effectively.
- **Incorrect:** No meaningful presentation or recording is submitted, or the submission is completely unrelated to the assigned project.
