#include <unistd.h>
#include <sys/wait.h>
#include <stdlib.h>
#include <fcntl.h>
#include <string>

char CHILD_PROG[] = "child";

bool read_line(std::string &line) {
    line.clear();
    char c;
    while (true) {
        ssize_t n = read(0, &c, 1);
        if (n == 0) return !line.empty();
        if (n < 0) {
            write(2, "read failed\n", 12);
            return false;
        }
        if (c == '\n') return true;
        line.push_back(c);
    }
}

int main() {
    std::string file1, file2;

    write(1, "file for child1: ", 17);
    if (!read_line(file1)) return 1;

    write(1, "file for child2: ", 17);
    if (!read_line(file2)) return 1;

    int pipe1[2], pipe2[2];
    if (pipe(pipe1) == -1) {
        write(2, "pipe1 failed\n", 13);
        return 1;
    }
    if (pipe(pipe2) == -1) {
        write(2, "pipe2 failed\n", 13);
        return 1;
    }

    char path[1024];
    ssize_t len = readlink("/proc/self/exe", path, sizeof(path) - 1);
    if (len == -1) {
        write(2, "readlink failed\n", 16);
        return 1;
    }
    while (len > 0 && path[len] != '/') --len;
    path[len] = '\0';

    std::string child_path(path);
    child_path.push_back('/');
    child_path.append(CHILD_PROG);

    pid_t pid1 = fork();
    if (pid1 == -1) {
        write(2, "fork1 failed\n", 13);
        return 1;
    }
    if (pid1 == 0) {
        close(pipe1[1]);
        close(pipe2[0]);
        close(pipe2[1]);
        dup2(pipe1[0], 0);
        close(pipe1[0]);

        char *args[] = { CHILD_PROG, (char *)file1.c_str(), NULL };
        execv(child_path.c_str(), args);
        write(2, "execv1 failed\n", 14);
        _exit(1);
    }

    pid_t pid2 = fork();
    if (pid2 == -1) {
        write(2, "fork2 failed\n", 13);
        return 1;
    }
    if (pid2 == 0) {
        close(pipe2[1]);
        close(pipe1[0]);
        close(pipe1[1]);
        dup2(pipe2[0], 0);
        close(pipe2[0]);

        char *args[] = { CHILD_PROG, (char *)file2.c_str(), NULL };
        execv(child_path.c_str(), args);
        write(2, "execv2 failed\n", 14);
        _exit(1);
    }

    close(pipe1[0]);
    close(pipe2[0]);

    write(1, "enter lines:\n", 13);

    std::string line;
    int line_no = 0;

    while (read_line(line)) {
        if (line.empty()) break;
        ++line_no;

        int target = (line_no % 2 == 1) ? pipe1[1] : pipe2[1];
        line.push_back('\n');

        if (write(target, line.data(), line.size()) != (ssize_t)line.size()) {
            write(2, "write pipe failed\n", 18);
            break;
        }
    }

    close(pipe1[1]);
    close(pipe2[1]);

    waitpid(pid1, NULL, 0);
    waitpid(pid2, NULL, 0);

    write(1, "done\n", 5);
    return 0;
}