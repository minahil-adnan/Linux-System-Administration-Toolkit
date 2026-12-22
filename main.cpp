// ============================================================
//  LINUX SYSTEM ADMINISTRATION TOOLKIT (Operating Systems Project)
//  Build:  g++ -Wall -o toolkit main.cpp
//  Run:    ./toolkit
// ============================================================
#include <iostream>
#include <string>
#include <limits>
#include <cstdlib>
#include <cstdio>
#include <csignal>
#include <cerrno>
#include <cstring>
#include <cctype>
#include <ctime>
#include <fstream>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
using namespace std;

// ---------- Execution log (challenge feature) ----------
void logOp(const string& msg) {
    ofstream f("operations.log", ios::app);
    if (!f) return;
    time_t t = time(nullptr);
    char buf[32];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", localtime(&t));
    f << "[" << buf << "] " << msg << "\n";
}

// ---------- Input helpers ----------
int readInt(const string& prompt) {
    int value;
    while (true) {
        cout << prompt;
        if (cin >> value) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return value;
        }
        if (cin.eof()) exit(0);
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input! Please enter a number.\n";
    }
}

string runCommand(const string& cmd) {
    string result;
    FILE* pipe = popen(cmd.c_str(), "r");
    if (!pipe) return "Error: command could not be run\n";
    char buffer[256];
    while (fgets(buffer, sizeof(buffer), pipe)) result += buffer;
    pclose(pipe);
    return result;
}

bool isSafeName(const string& s) {
    if (s.empty()) return false;
    for (char c : s)
        if (!isalnum((unsigned char)c) && c != '_' && c != '-' && c != '.') return false;
    return true;
}

bool isSafePath(const string& s) {
    if (s.empty()) return false;
    if (s.find('/') != string::npos) return false;
    if (s == "." || s == "..") return false;
    return true;
}

bool pathExists(const string& p) {
    struct stat st;
    return stat(p.c_str(), &st) == 0;
}

bool askName(const string& prompt, string& name) {
    cout << prompt;
    getline(cin, name);
    if (!isSafePath(name)) {
        cout << "Error: Invalid name! (empty, '/' or '..' not allowed)\n";
        return false;
    }
    return true;
}

bool copyFile(const string& from, const string& to) {
    ifstream in(from, ios::binary);
    ofstream out(to, ios::binary);
    if (!in || !out) return false;
    out << in.rdbuf();
    return true;
}

int parseOctal(const string& s) {
    if (s.size() < 3 || s.size() > 4) return -1;
    for (char c : s) if (c < '0' || c > '7') return -1;
    return (int)strtol(s.c_str(), nullptr, 8);
}

// ================= Module 1: System Information =================
void systemInfo() {
    cout << "\n-------- SYSTEM INFORMATION --------\n";
    cout << "Username: "         << runCommand("whoami");
    cout << "Operating System: " << runCommand("uname -sr");
    cout << "Date and Time: "    << runCommand("date '+%Y-%m-%d %H:%M:%S'");
    cout << "CPU Information: "  << runCommand("lscpu | grep 'Model name' | sed 's/Model name: *//'");
    cout << "Memory Usage: "     << runCommand("free -h | awk '/Mem:/ {print $3 \" used of \" $2}'");
    cout << "Disk Usage: "       << runCommand("df -h / | awk 'NR==2 {print $5 \" used (\" $3 \" of \" $2 \")\"}'");
    cout << "System Uptime: "    << runCommand("uptime -p");
    cout << "System information displayed successfully!\n";
    logOp("System information displayed");
}

// ================= Module 2: Process Monitoring =================
void processMonitoring() {
    cout << "\n-------- PROCESS MONITORING --------\n"
         << "1. Display Running Processes\n"
         << "2. Search for a Process\n"
         << "3. Terminate a Process\n";
    int choice = readInt("Enter choice: ");

    if (choice == 1) {
        cout << runCommand("ps -eo pid,user,stat,%mem,comm --sort=-%mem | head -n 16");
        logOp("Displayed running processes");
    }
    else if (choice == 2) {
        string name;
        cout << "Enter process name: ";
        getline(cin, name);
        if (!isSafeName(name)) { cout << "Invalid process name!\n"; return; }
        string out = runCommand("pgrep -x " + name);
        if (out.empty()) cout << "Process not found!\n";
        else {
            cout << "Process Found!\n";
            size_t start = 0, end;
            while ((end = out.find('\n', start)) != string::npos) {
                cout << "Process ID: " << out.substr(start, end - start) << "\n";
                start = end + 1;
            }
        }
        logOp("Searched process: " + name);
    }
    else if (choice == 3) {
        int pid = readInt("Enter PID to terminate: ");
        if (pid <= 1) { cout << "Invalid PID!\n"; return; }
        if (kill(pid, SIGTERM) == 0)
            cout << "Process " << pid << " terminated successfully!\n";
        else if (errno == ESRCH)
            cout << "Error: Process " << pid << " does not exist.\n";
        else if (errno == EPERM)
            cout << "Error: Permission denied, cannot terminate process " << pid << ".\n";
        else
            cout << "Error: " << strerror(errno) << "\n";
        logOp("Terminate attempted on PID " + to_string(pid));
    }
    else cout << "Invalid choice!\n";
}

// ================= Module 3: File and Directory Management =================
void fileManagement() {
    cout << "\n-------- FILE MANAGEMENT --------\n"
         << "1. Create File\n"
         << "2. Create Directory\n"
         << "3. Copy File\n"
         << "4. Rename File\n"
         << "5. Delete File\n"
         << "6. List Files\n"
         << "7. File Information\n";
    int choice = readInt("Enter choice: ");
    string a, b;

    if (choice == 1) {
        if (!askName("Enter file name: ", a)) return;
        if (pathExists(a)) { cout << "Error: '" << a << "' already exists!\n"; return; }
        ofstream f(a);
        if (!f) { cout << "Error: " << strerror(errno) << "\n"; return; }
        cout << "File created successfully!\n";
        logOp("Created file " + a);
    }
    else if (choice == 2) {
        if (!askName("Enter directory name: ", a)) return;
        if (pathExists(a)) { cout << "Error: '" << a << "' already exists!\n"; return; }
        if (mkdir(a.c_str(), 0755) == 0) { cout << "Directory created successfully!\n"; logOp("Created directory " + a); }
        else cout << "Error: " << strerror(errno) << "\n";
    }
    else if (choice == 3) {
        if (!askName("Enter source file name: ", a)) return;
        if (!pathExists(a)) { cout << "Error: '" << a << "' does not exist!\n"; return; }
        if (!askName("Enter destination file name: ", b)) return;
        if (pathExists(b)) { cout << "Error: '" << b << "' already exists!\n"; return; }
        if (copyFile(a, b)) { cout << "File copied successfully!\n"; logOp("Copied " + a + " to " + b); }
        else cout << "Error: Copy failed: " << strerror(errno) << "\n";
    }
    else if (choice == 4) {
        if (!askName("Enter current name: ", a)) return;
        if (!pathExists(a)) { cout << "Error: '" << a << "' does not exist!\n"; return; }
        if (!askName("Enter new name: ", b)) return;
        if (pathExists(b)) { cout << "Error: '" << b << "' already exists!\n"; return; }
        if (rename(a.c_str(), b.c_str()) == 0) { cout << "File renamed successfully!\n"; logOp("Renamed " + a + " to " + b); }
        else cout << "Error: " << strerror(errno) << "\n";
    }
    else if (choice == 5) {
        if (!askName("Enter file name to delete: ", a)) return;
        if (!pathExists(a)) { cout << "Error: '" << a << "' does not exist!\n"; return; }
        if (unlink(a.c_str()) == 0) { cout << "File deleted successfully!\n"; logOp("Deleted " + a); }
        else cout << "Error: " << strerror(errno) << "\n";
    }
    else if (choice == 6) {
        cout << runCommand("ls -l");
        logOp("Listed files");
    }
    else if (choice == 7) {
        if (!askName("Enter file name: ", a)) return;
        struct stat st;
        if (stat(a.c_str(), &st) != 0) { cout << "Error: '" << a << "' does not exist!\n"; return; }
        cout << "Name: " << a << "\n"
             << "Size: " << st.st_size << " bytes\n"
             << "Type: " << (S_ISDIR(st.st_mode) ? "Directory" : "Regular file") << "\n"
             << "Permissions (octal): " << oct << (st.st_mode & 0777) << dec << "\n"
             << "Last modified: " << ctime(&st.st_mtime);
        logOp("Viewed info of " + a);
    }
    else cout << "Invalid choice!\n";
}


// ================= Module 4: fork() =================
void processCreation() {
    cout << "\n-------- PROCESS CREATION --------\n";
    cout << "Creating child processes...\n";
    cout << "Parent PID: " << getpid() << endl;

    pid_t pid1 = fork();
    if (pid1 < 0) { cout << "Error: fork() failed: " << strerror(errno) << "\n"; return; }
    if (pid1 == 0) {
        int sum = 0;
        for (int i = 1; i <= 5; i++) sum += i;
        cout << "Child 1 PID: " << getpid() << " (Parent: " << getppid() << ")\n"
             << "Child 1: Task = sum of 1 to 5 = " << sum << "\n"
             << "Child 1: Task completed." << endl;
        _exit(0);
    }

    pid_t pid2 = fork();
    if (pid2 < 0) {
        cout << "Error: fork() failed: " << strerror(errno) << "\n";
        waitpid(pid1, nullptr, 0);
        return;
    }
    if (pid2 == 0) {
        string s = "hello";
        string rev(s.rbegin(), s.rend());
        cout << "Child 2 PID: " << getpid() << " (Parent: " << getppid() << ")\n"
             << "Child 2: Task = reverse of 'hello' = " << rev << "\n"
             << "Child 2: Task completed." << endl;
        _exit(0);
    }

    cout << "Parent: Waiting for both children..." << endl;
    waitpid(pid1, nullptr, 0);
    waitpid(pid2, nullptr, 0);
    cout << "Parent: Both child processes completed.\n";
    logOp("fork demo: 2 children created and completed");
}

// ================= Module 5: exec() =================
void processExecution() {
    cout << "\n-------- PROCESS EXECUTION --------\n";
    cout << "Before exec() call" << endl;
    pid_t pid = fork();
    if (pid < 0) { cout << "Error: fork() failed: " << strerror(errno) << "\n"; return; }
    if (pid == 0) {
        cout << "Executing another program..." << endl;
        execlp("echo", "echo", "Hello from the executed program!", (char*)NULL);
        cout << "Error: exec() failed: " << strerror(errno) << endl;
        _exit(1);
    }
    waitpid(pid, nullptr, 0);
    cout << "Execution completed.\n";

    cout << "\nWhy statements after a successful exec() do not run:\n"
         << "  exec() REPLACES the child's code, data and stack with the new\n"
         << "  program. The old program no longer exists in that process, so the\n"
         << "  lines written after exec() are gone. They only run if exec() fails,\n"
         << "  because then nothing was replaced.\n";

    cout << "\nTesting exec() failure with a non-existent program..." << endl;
    pid_t pid2 = fork();
    if (pid2 < 0) { cout << "Error: fork() failed: " << strerror(errno) << "\n"; return; }
    if (pid2 == 0) {
        execlp("no_such_program_xyz", "no_such_program_xyz", (char*)NULL);
        cout << "Child: exec() failed as expected: " << strerror(errno) << endl;
        cout << "Child: this line runs ONLY because exec() failed." << endl;
        _exit(1);
    }
    waitpid(pid2, nullptr, 0);
    cout << "Parent: failure case handled.\n";
    logOp("exec demo executed");
}

// ================= Module 6: Termination and Synchronization =================
void demoWaitStatus() {
    cout << "\n--- Demo: wait(), exit(0)/exit(1), exit status ---\n";
    cout << "Parent: Waiting for child..." << endl;
    pid_t pid = fork();
    if (pid < 0) { cout << "Error: fork() failed\n"; return; }
    if (pid == 0) {
        cout << "Child: Performing task..." << endl;
        sleep(1);
        cout << "Child: Task completed.\nChild: Terminating with exit(0)." << endl;
        exit(0);
    }
    int status;
    wait(&status);
    cout << "Parent: Child process finished.\n";
    if (WIFEXITED(status)) cout << "Child Exit Status: " << WEXITSTATUS(status) << "\n";

    cout << "\nNow a child that fails with exit(1), collected using waitpid():" << endl;
    pid_t pid2 = fork();
    if (pid2 < 0) { cout << "Error: fork() failed\n"; return; }
    if (pid2 == 0) { cout << "Child: Something went wrong, exit(1)." << endl; exit(1); }
    waitpid(pid2, &status, 0);
    if (WIFEXITED(status)) cout << "Child Exit Status: " << WEXITSTATUS(status) << "\n";
    logOp("Sync demo: wait/waitpid/exit status");
}

void demoZombie() {
    cout << "\n--- Demo: Zombie process ---\n";
    pid_t pid = fork();
    if (pid < 0) { cout << "Error: fork() failed\n"; return; }
    if (pid == 0) {
        cout << "Child (PID " << getpid() << "): exiting immediately." << endl;
        _exit(0);
    }
    sleep(1);
    cout << "Parent: I have NOT called wait(). Child " << pid << " is now a ZOMBIE:\n";
    cout << runCommand("ps -o pid,stat,comm -p " + to_string(pid));
    cout << "(STAT 'Z' = zombie / defunct)\n";
    waitpid(pid, nullptr, 0);
    cout << "Parent: Now called waitpid(). Zombie removed.\n";
    logOp("Zombie demo");
}

void demoOrphan() {
    cout << "\n--- Demo: Orphan process ---\n";
    pid_t mid = fork();
    if (mid < 0) { cout << "Error: fork() failed\n"; return; }
    if (mid == 0) {
        pid_t grand = fork();
        if (grand == 0) {
            pid_t before = getppid();
            cout << "Grandchild: my parent is PID " << before << "." << endl;
            sleep(2);
            cout << "Grandchild: parent exited! New parent is PID " << getppid()
                 << " (adopted by init/systemd)." << endl;
            _exit(0);
        }
        sleep(1);
        cout << "Middle process (PID " << getpid() << "): exiting now, grandchild becomes ORPHAN." << endl;
        _exit(0);
    }
    waitpid(mid, nullptr, 0);
    sleep(3);
    logOp("Orphan demo");
}

void processSync() {
    cout << "\n-------- PROCESS SYNCHRONIZATION --------\n"
         << "1. wait()/waitpid() and exit status\n"
         << "2. Zombie process demo\n"
         << "3. Orphan process demo\n"
         << "4. Explanation (normal vs orphan vs zombie)\n";
    int choice = readInt("Enter choice: ");
    if (choice == 1) demoWaitStatus();
    else if (choice == 2) demoZombie();
    else if (choice == 3) demoOrphan();
    else if (choice == 4) {
        cout << "\nNormal termination: child finishes, calls exit(), and the parent\n"
             << "  collects its status with wait()/waitpid(); all resources are freed.\n"
             << "Zombie: child has exited but the parent has NOT called wait(). The\n"
             << "  process table entry (PID + exit status) stays, state 'Z'. It uses\n"
             << "  no CPU/memory, but wastes a PID slot until the parent reaps it.\n"
             << "Orphan: parent exits while the child is still running. The child is\n"
             << "  adopted by init/systemd (PID 1), which later reaps it when done.\n";
    }
    else cout << "Invalid choice!\n";
}

// ================= Module 7: File Permissions =================
void filePermissions() {
    cout << "\n-------- FILE PERMISSIONS --------\n";
    string f;
    if (!askName("Enter file name: ", f)) return;
    struct stat st;
    if (stat(f.c_str(), &st) != 0) { cout << "Error: '" << f << "' does not exist!\n"; return; }
    cout << "Current Permissions: " << oct << (st.st_mode & 0777) << dec << "\n";
    cout << "r = read (4), w = write (2), x = execute (1). Digits = owner, group, others.\n"
         << "755 = rwxr-xr-x, 644 = rw-r--r--, 700 = rwx------\n";

    cout << "Enter new permissions (e.g. 755, 644, 700): ";
    string p;
    getline(cin, p);
    int mode = parseOctal(p);
    if (mode < 0) { cout << "Error: Invalid permission value!\n"; return; }
    if (chmod(f.c_str(), mode) != 0) { cout << "Error: Could not change permissions: " << strerror(errno) << "\n"; return; }
    stat(f.c_str(), &st);
    cout << "Permissions updated successfully!\nNew Permissions: " << oct << (st.st_mode & 0777) << dec << "\n";
    logOp("chmod " + p + " " + f);
}

// ================= Option 8: Advanced Features =================
// Challenge 1: Execution Log viewer
void viewLog() {
    ifstream f("operations.log");
    if (!f) { cout << "Log is empty.\n"; return; }
    string line;
    while (getline(f, line)) cout << line << "\n";
}

// Challenge 2: Permission Analyzer
void permissionAnalyzer() {
    string f;
    if (!askName("Enter file name: ", f)) return;
    struct stat st;
    if (stat(f.c_str(), &st) != 0) { cout << "Error: '" << f << "' does not exist!\n"; return; }
    const char* who[3] = {"Owner", "Group", "Others"};
    int shift[3] = {6, 3, 0};
    for (int i = 0; i < 3; i++) {
        int m = (st.st_mode >> shift[i]) & 7;
        cout << who[i] << ": read=" << ((m & 4) ? "YES" : "NO")
             << "  write=" << ((m & 2) ? "YES" : "NO")
             << "  execute=" << ((m & 1) ? "YES" : "NO") << "\n";
    }
    logOp("Permission analyzer on " + f);
}

// Challenge 3: Multiple Child Management (3 children, different exit codes, waitpid)
void multipleChildren() {
    int codes[3] = {0, 1, 42};
    pid_t pids[3];
    for (int i = 0; i < 3; i++) {
        pids[i] = fork();
        if (pids[i] < 0) { cout << "Error: fork() failed\n"; return; }
        if (pids[i] == 0) _exit(codes[i]);
    }
    for (int i = 0; i < 3; i++) {
        int status;
        waitpid(pids[i], &status, 0);
        cout << "Child " << i + 1 << " (PID " << pids[i] << ") exited with code "
             << (WIFEXITED(status) ? WEXITSTATUS(status) : -1) << "\n";
    }
    logOp("Multiple child management");
}

// Challenge 4: System Health Report
void healthReport() {
    cout << "\n-------- SYSTEM HEALTH REPORT --------\n";
    cout << "CPU:    " << runCommand("lscpu | grep 'Model name' | sed 's/Model name: *//'");
    cout << "Load:   " << runCommand("cut -d' ' -f1-3 /proc/loadavg");
    cout << "Memory: " << runCommand("free -h | awk '/Mem:/ {print $3 \" used of \" $2}'");
    cout << "Disk:   " << runCommand("df -h / | awk 'NR==2 {print $5 \" used\"}'");
    cout << "Uptime: " << runCommand("uptime -p");
    logOp("Health report generated");
}

// Integration Challenge: Student File Processing System
void integrationChallenge() {
    cout << "\n===== INTEGRATION CHALLENGE: Student File Processing System =====\n";
    const string dir = "StudentRecords", file = "StudentRecords/student.txt";

    cout << "Step 1: Creating directory " << dir << "...\n";
    if (mkdir(dir.c_str(), 0755) == 0) cout << "  Directory created.\n";
    else if (errno == EEXIST) cout << "  Directory already exists, continuing.\n";
    else { cout << "  Error: " << strerror(errno) << "\n"; return; }

    cout << "Step 2: Creating " << file << "...\n";
    {
        ofstream f(file, ios::app);
        if (!f) { cout << "  Error creating file.\n"; return; }
        f << "Student record\n";
    }
    cout << "  File ready.\n";

    cout << "Step 3: Setting permission 644...\n";
    if (chmod(file.c_str(), 0644) != 0) { cout << "  Error: " << strerror(errno) << "\n"; return; }
    cout << "  Permissions set to 644.\n";

    cout << "Step 4: Creating child process with fork()...\n" << flush;
    pid_t pid = fork();
    if (pid < 0) { cout << "  Error: fork() failed\n"; return; }
    if (pid == 0) {
        cout << "Step 5: Child (PID " << getpid() << ") executing 'ls -l' via exec()...\n" << flush;
        execlp("ls", "ls", "-l", file.c_str(), (char*)NULL);
        cout << "  exec() failed: " << strerror(errno) << endl;
        _exit(1);
    }
    cout << "Step 6: Parent waiting for child with waitpid()...\n" << flush;
    int status;
    waitpid(pid, &status, 0);

    cout << "Step 7: Final process status: ";
    if (WIFEXITED(status)) cout << "child exited normally with status " << WEXITSTATUS(status) << "\n";
    else cout << "child did not exit normally\n";

    cout << "Step 8: Creating backup...\n";
    mkdir("backup", 0755);
    if (copyFile(file, "backup/student_backup.txt")) cout << "  Backup saved: backup/student_backup.txt\n";
    else cout << "  Backup failed!\n";

    cout << "Integration challenge completed!\n";
    logOp("Integration challenge completed");
}

void advancedFeatures() {
    cout << "\n-------- ADVANCED FEATURES --------\n"
         << "1. Execution Log (view log file)\n"
         << "2. Permission Analyzer\n"
         << "3. Multiple Child Management\n"
         << "4. System Health Report\n"
         << "5. Integration Challenge (Student File Processing)\n";
    int choice = readInt("Enter choice: ");
    if (choice == 1) viewLog();
    else if (choice == 2) permissionAnalyzer();
    else if (choice == 3) multipleChildren();
    else if (choice == 4) healthReport();
    else if (choice == 5) integrationChallenge();
    else cout << "Invalid choice!\n";
}

// ================= Menu and main =================
void showMenu() {
    cout << "\n========================================\n"
         << " LINUX SYSTEM ADMINISTRATION TOOLKIT\n"
         << "========================================\n"
         << "1. System Information\n"
         << "2. Process Monitoring\n"
         << "3. File and Directory Management\n"
         << "4. Process Creation (fork)\n"
         << "5. Process Execution (exec)\n"
         << "6. Process Termination and Synchronization\n"
         << "7. File Permissions Management\n"
         << "8. Advanced Features\n"
         << "9. Exit\n";
}

int main() {
    while (true) {
        showMenu();
        int choice = readInt("Enter your choice: ");
        switch (choice) {
            case 1: systemInfo();        break;
            case 2: processMonitoring(); break;
            case 3: fileManagement();    break;
            case 4: processCreation();   break;
            case 5: processExecution();  break;
            case 6: processSync();       break;
            case 7: filePermissions();   break;
            case 8: advancedFeatures();  break;
            case 9: cout << "Goodbye!\n"; return 0;
            default: cout << "Invalid choice! Please select 1-9.\n";
        }
    }
}
