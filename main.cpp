#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <numeric>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

enum class GradeMethod {
    Average,
    Median
};

enum class SortKey {
    Name,
    Surname
};

class Person {
public:
    Person() = default;

    Person(std::string firstName, std::string surname, std::vector<int> homework, int exam)
        : firstName_(std::move(firstName)),
          surname_(std::move(surname)),
          homework_(std::move(homework)),
          exam_(exam) {
        validate();
    }

    // Rule of three: explicit copy constructor.
    Person(const Person& other)
        : firstName_(other.firstName_),
          surname_(other.surname_),
          homework_(other.homework_),
          exam_(other.exam_) {}

    // Rule of three: explicit copy assignment.
    Person& operator=(const Person& other) {
        if (this != &other) {
            firstName_ = other.firstName_;
            surname_ = other.surname_;
            homework_ = other.homework_;
            exam_ = other.exam_;
        }
        return *this;
    }

    // Rule of three: explicit destructor.
    ~Person() = default;

    const std::string& firstName() const {
        return firstName_;
    }

    const std::string& surname() const {
        return surname_;
    }

    double finalByAverage() const {
        return 0.4 * homeworkAverage() + 0.6 * static_cast<double>(exam_);
    }

    double finalByMedian() const {
        return 0.4 * homeworkMedian() + 0.6 * static_cast<double>(exam_);
    }

    friend std::istream& operator>>(std::istream& in, Person& person);
    friend std::ostream& operator<<(std::ostream& out, const Person& person);

private:
    std::string firstName_;
    std::string surname_;
    std::vector<int> homework_;
    int exam_ = 0;

    static bool validGrade(int value) {
        return value >= 1 && value <= 10;
    }

    void validate() const {
        if (firstName_.empty() || surname_.empty()) {
            throw std::invalid_argument("Name and surname must not be empty.");
        }
        if (homework_.empty()) {
            throw std::invalid_argument("At least one homework mark is required.");
        }
        if (!validGrade(exam_)) {
            throw std::invalid_argument("Exam mark must be in range [1, 10].");
        }
        for (int hw : homework_) {
            if (!validGrade(hw)) {
                throw std::invalid_argument("Homework marks must be in range [1, 10].");
            }
        }
    }

    double homeworkAverage() const {
        const double sum = std::accumulate(homework_.begin(), homework_.end(), 0.0);
        return sum / static_cast<double>(homework_.size());
    }

    double homeworkMedian() const {
        std::vector<int> sorted = homework_;
        std::sort(sorted.begin(), sorted.end());
        const std::size_t n = sorted.size();
        if (n % 2 == 1) {
            return static_cast<double>(sorted[n / 2]);
        }
        return (static_cast<double>(sorted[n / 2 - 1]) + static_cast<double>(sorted[n / 2])) / 2.0;
    }
};

std::istream& operator>>(std::istream& in, Person& person) {
    std::string line;
    if (!std::getline(in >> std::ws, line)) {
        return in;
    }

    std::istringstream parser(line);
    std::string firstName;
    std::string surname;

    if (!(parser >> firstName >> surname)) {
        in.setstate(std::ios::failbit);
        return in;
    }

    std::vector<int> marks;
    int value = 0;
    while (parser >> value) {
        marks.push_back(value);
    }

    if (marks.size() < 2) {
        in.setstate(std::ios::failbit);
        return in;
    }

    const int exam = marks.back();
    marks.pop_back();

    try {
        person = Person(firstName, surname, std::move(marks), exam);
    } catch (const std::exception&) {
        in.setstate(std::ios::failbit);
    }

    return in;
}

std::ostream& operator<<(std::ostream& out, const Person& person) {
    out << std::left << std::setw(18) << person.firstName_
        << std::setw(18) << person.surname_
        << std::right << std::fixed << std::setprecision(2)
        << std::setw(14) << person.finalByAverage() << " | "
        << std::setw(12) << person.finalByMedian();
    return out;
}

struct Options {
    bool interactive = false;
    bool generate = false;
    std::size_t generateCount = 0;
    std::size_t homeworkCount = 0;
    std::string generateOutput;

    std::string inputFile;
    std::string outputFile;

    SortKey sortKey = SortKey::Name;
    GradeMethod method = GradeMethod::Average;
    bool printBothMethods = true;
    std::size_t limit = std::numeric_limits<std::size_t>::max();
};

std::size_t parsePositiveSizeT(const std::string& raw, const std::string& fieldName) {
    std::size_t parsed = 0;
    try {
        std::size_t consumed = 0;
        parsed = std::stoull(raw, &consumed);
        if (consumed != raw.size()) {
            throw std::invalid_argument("contains non-digit characters");
        }
    } catch (const std::exception&) {
        throw std::invalid_argument(fieldName + " must be a positive integer.");
    }

    if (parsed == 0) {
        throw std::invalid_argument(fieldName + " must be greater than zero.");
    }
    return parsed;
}

std::vector<std::string> splitWhitespace(const std::string& line) {
    std::istringstream iss(line);
    std::vector<std::string> tokens;
    std::string token;
    while (iss >> token) {
        tokens.push_back(token);
    }
    return tokens;
}

std::size_t detectHomeworkCountFromHeader(const std::string& headerLine) {
    const std::vector<std::string> columns = splitWhitespace(headerLine);
    if (columns.size() < 4) {
        throw std::runtime_error("Header must include Name, Surname, at least one HW, and Exam columns.");
    }
    return columns.size() - 3;
}

std::vector<Person> readStudentsFromFile(const std::string& path) {
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("Failed to open input file: " + path);
    }

    std::string header;
    if (!std::getline(input, header)) {
        throw std::runtime_error("Input file is empty: " + path);
    }

    const std::size_t homeworkCount = detectHomeworkCountFromHeader(header);

    std::vector<Person> students;
    students.reserve(1024);

    std::string line;
    std::size_t lineNumber = 1;
    while (std::getline(input, line)) {
        ++lineNumber;

        if (line.find_first_not_of(" \t\r\n") == std::string::npos) {
            continue;
        }

        std::istringstream parser(line);
        std::string firstName;
        std::string surname;
        if (!(parser >> firstName >> surname)) {
            throw std::runtime_error("Invalid row at line " + std::to_string(lineNumber) + ".");
        }

        std::vector<int> homework;
        homework.reserve(homeworkCount);

        int mark = 0;
        for (std::size_t i = 0; i < homeworkCount; ++i) {
            if (!(parser >> mark)) {
                throw std::runtime_error("Missing homework mark at line " + std::to_string(lineNumber) + ".");
            }
            homework.push_back(mark);
        }

        int exam = 0;
        if (!(parser >> exam)) {
            throw std::runtime_error("Missing exam mark at line " + std::to_string(lineNumber) + ".");
        }

        int extra = 0;
        if (parser >> extra) {
            throw std::runtime_error("Unexpected extra data at line " + std::to_string(lineNumber) + ".");
        }

        students.emplace_back(firstName, surname, std::move(homework), exam);
    }

    return students;
}

void sortStudents(std::vector<Person>& students, SortKey key) {
    std::sort(students.begin(), students.end(), [key](const Person& a, const Person& b) {
        if (key == SortKey::Name) {
            return std::tie(a.firstName(), a.surname()) < std::tie(b.firstName(), b.surname());
        }
        return std::tie(a.surname(), a.firstName()) < std::tie(b.surname(), b.firstName());
    });
}

void printHeader(std::ostream& out, GradeMethod method, bool printBothMethods) {
    out << std::left << std::setw(18) << "Name"
        << std::setw(18) << "Surname";

    if (printBothMethods) {
        out << std::right << std::setw(14) << "Final (Avg.)"
            << " | " << std::setw(12) << "Final (Med.)";
    } else if (method == GradeMethod::Average) {
        out << std::right << std::setw(14) << "Final_Point(Av.)";
    } else {
        out << std::right << std::setw(14) << "Final_Point(Md.)";
    }
    out << '\n';

    if (printBothMethods) {
        out << std::string(65, '-') << '\n';
    } else {
        out << std::string(50, '-') << '\n';
    }
}

void printStudents(const std::vector<Person>& students,
                   std::ostream& out,
                   GradeMethod method,
                   bool printBothMethods,
                   std::size_t limit) {
    printHeader(out, method, printBothMethods);

    const std::size_t rows = std::min(students.size(), limit);
    for (std::size_t i = 0; i < rows; ++i) {
        const Person& student = students[i];
        out << std::left << std::setw(18) << student.firstName()
            << std::setw(18) << student.surname();

        out << std::right << std::fixed << std::setprecision(2);
        if (printBothMethods) {
            out << std::setw(14) << student.finalByAverage()
                << " | " << std::setw(12) << student.finalByMedian();
        } else if (method == GradeMethod::Average) {
            out << std::setw(14) << student.finalByAverage();
        } else {
            out << std::setw(14) << student.finalByMedian();
        }
        out << '\n';
    }

    if (rows < students.size()) {
        out << "... output limited to " << rows << " rows (total students: " << students.size() << ")\n";
    }
}

void generateRandomFile(const std::string& outputPath, std::size_t studentCount, std::size_t homeworkCount) {
    std::ofstream out(outputPath);
    if (!out) {
        throw std::runtime_error("Failed to create output file: " + outputPath);
    }

    out << std::left << std::setw(20) << "Name"
        << std::setw(20) << "Surname";
    for (std::size_t i = 1; i <= homeworkCount; ++i) {
        out << std::setw(10) << ("HW" + std::to_string(i));
    }
    out << "Exam\n";

    std::mt19937 rng(static_cast<unsigned int>(std::chrono::high_resolution_clock::now().time_since_epoch().count()));
    std::uniform_int_distribution<int> dist(1, 10);

    for (std::size_t i = 1; i <= studentCount; ++i) {
        out << std::left << std::setw(20) << ("Name" + std::to_string(i))
            << std::setw(20) << ("Surname" + std::to_string(i));
        for (std::size_t hw = 0; hw < homeworkCount; ++hw) {
            out << std::setw(10) << dist(rng);
        }
        out << dist(rng) << '\n';
    }
}

void printUsage() {
    std::cout << "Usage:\n"
              << "  student_grades --interactive\n"
              << "  student_grades --input <file> [--sort name|surname] [--method avg|med|both] [--output <file>] [--limit N]\n"
              << "  student_grades --generate <studentCount> <homeworkCount> <outputFile>\n";
}

Options parseOptions(int argc, char* argv[]) {
    Options options;

    if (argc == 1) {
        options.interactive = true;
        options.printBothMethods = false;
        options.method = GradeMethod::Average;
        return options;
    }

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];

        if (arg == "--help" || arg == "-h") {
            printUsage();
            std::exit(0);
        }

        if (arg == "--interactive") {
            options.interactive = true;
            options.printBothMethods = false;
            continue;
        }

        if (arg == "--input") {
            if (i + 1 >= argc) {
                throw std::invalid_argument("Missing value for --input");
            }
            options.inputFile = argv[++i];
            continue;
        }

        if (arg == "--output") {
            if (i + 1 >= argc) {
                throw std::invalid_argument("Missing value for --output");
            }
            options.outputFile = argv[++i];
            continue;
        }

        if (arg == "--sort") {
            if (i + 1 >= argc) {
                throw std::invalid_argument("Missing value for --sort");
            }
            const std::string sortValue = argv[++i];
            if (sortValue == "name") {
                options.sortKey = SortKey::Name;
            } else if (sortValue == "surname") {
                options.sortKey = SortKey::Surname;
            } else {
                throw std::invalid_argument("--sort must be 'name' or 'surname'.");
            }
            continue;
        }

        if (arg == "--method") {
            if (i + 1 >= argc) {
                throw std::invalid_argument("Missing value for --method");
            }
            const std::string methodValue = argv[++i];
            if (methodValue == "avg") {
                options.method = GradeMethod::Average;
                options.printBothMethods = false;
            } else if (methodValue == "med") {
                options.method = GradeMethod::Median;
                options.printBothMethods = false;
            } else if (methodValue == "both") {
                options.printBothMethods = true;
            } else {
                throw std::invalid_argument("--method must be 'avg', 'med', or 'both'.");
            }
            continue;
        }

        if (arg == "--limit") {
            if (i + 1 >= argc) {
                throw std::invalid_argument("Missing value for --limit");
            }
            options.limit = parsePositiveSizeT(argv[++i], "limit");
            continue;
        }

        if (arg == "--generate") {
            if (i + 3 >= argc) {
                throw std::invalid_argument("--generate requires 3 values: <studentCount> <homeworkCount> <outputFile>");
            }

            options.generate = true;
            options.generateCount = parsePositiveSizeT(argv[++i], "studentCount");
            options.homeworkCount = parsePositiveSizeT(argv[++i], "homeworkCount");
            options.generateOutput = argv[++i];
            continue;
        }

        throw std::invalid_argument("Unknown argument: " + arg);
    }

    if (options.generate && (!options.inputFile.empty() || options.interactive)) {
        throw std::invalid_argument("--generate cannot be combined with --input or --interactive.");
    }

    if (!options.generate && !options.interactive && options.inputFile.empty()) {
        throw std::invalid_argument("Provide --input <file>, use --interactive, or use --generate.");
    }

    return options;
}

void runInteractive() {
    std::cout << "Interactive mode\n";
    std::cout << "Enter one student in this format:\n";
    std::cout << "Name Surname HW1 HW2 ... HWn Exam\n\n";
    std::cout << "Input: ";

    Person student;
    if (!(std::cin >> student)) {
        throw std::runtime_error("Invalid input format. Example: Name1 Surname1 8 9 10 7");
    }

    std::string choice;
    std::cout << "Calculation method (avg/med): ";
    std::cin >> choice;

    GradeMethod method = GradeMethod::Average;
    if (choice == "med") {
        method = GradeMethod::Median;
    }

    const std::vector<Person> single{student};
    printStudents(single, std::cout, method, false, 1);
}

int main(int argc, char* argv[]) {
    try {
        const Options options = parseOptions(argc, argv);

        if (options.generate) {
            generateRandomFile(options.generateOutput, options.generateCount, options.homeworkCount);
            std::cout << "Generated file: " << options.generateOutput
                      << " (students: " << options.generateCount
                      << ", homework columns: " << options.homeworkCount << ")\n";
            return 0;
        }

        if (options.interactive) {
            runInteractive();
            return 0;
        }

        const auto start = std::chrono::steady_clock::now();
        std::vector<Person> students = readStudentsFromFile(options.inputFile);
        sortStudents(students, options.sortKey);
        const auto end = std::chrono::steady_clock::now();
        const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();

        std::ofstream outputFile;
        std::ostream* out = &std::cout;
        if (!options.outputFile.empty()) {
            outputFile.open(options.outputFile);
            if (!outputFile) {
                throw std::runtime_error("Failed to open output file: " + options.outputFile);
            }
            out = &outputFile;
        }

        printStudents(students, *out, options.method, options.printBothMethods, options.limit);

        std::cout << "Processed " << students.size() << " students in " << ms << " ms." << '\n';
        if (!options.outputFile.empty()) {
            std::cout << "Results written to: " << options.outputFile << '\n';
        }

        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << '\n';
        printUsage();
        return 1;
    }
}
