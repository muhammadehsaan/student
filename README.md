# Student Grade Calculator (v0.1)

This project calculates student final points using the formula:

`Final = 0.4 * HW + 0.6 * Exam`

Where `HW` can be either:
- homework average, or
- homework median.

## Implemented Assignment Requirements

- `Person` class with:
  - first name and surname
  - homework results
  - exam result
  - final grade calculation by average or median
- Rule of three implemented:
  - copy constructor
  - copy assignment operator
  - destructor
- Overloaded stream operators:
  - input with `operator>>`
  - output with `operator<<`
- Homework count is variable (`std::vector<int>`)
- Random data file generation supported
- File reading supported (`Name Surname HW... Exam` format)
- Sorted output by name or surname
- Formatted table output with precision of 2 decimal places

## Build

### g++ (MinGW/MSYS2)

```bash
g++ -std=c++17 -O2 -Wall -Wextra -pedantic main.cpp -o student_grades
```

### Visual Studio compiler (Developer Command Prompt)

```bat
cl /std:c++17 /O2 /EHsc main.cpp /Fe:student_grades.exe
```

## Usage

### 1) Interactive mode (manual input)

```bash
student_grades --interactive
```

Input format:

```text
Name Surname HW1 HW2 ... HWn Exam
```

Example:

```text
Ali Khan 8 9 10 7
```

### 2) Read from file and print both avg+med finals

```bash
student_grades --input Students.txt --sort surname --method both
```

### 3) Save result to file

```bash
student_grades --input Students.txt --method both --output results.txt
```

### 4) Limit printed rows (useful for very large files)

```bash
student_grades --input students1000000.txt --method both --limit 20
```

### 5) Generate random dataset

```bash
student_grades --generate 1000 5 Students.txt
```

This creates 1000 students with 5 homework marks each.

## Run with provided files

```bash
student_grades --input "C:/Users/35750/Downloads/students10000.txt" --method both --sort surname --limit 20
student_grades --input "C:/Users/35750/Downloads/students100000.txt" --method both --sort surname --limit 20
student_grades --input "C:/Users/35750/Downloads/students1000000 (1).txt" --method both --sort surname --limit 20
```

## Notes

- Input marks are validated in range `[1, 10]`.
- Header is auto-detected to determine homework count.
- Program reports processing time after reading and sorting.
