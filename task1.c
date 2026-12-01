// Завдання 1: конвеєр "ls -l | grep .c"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

int main(void) {
    int fd[2];                       // fd[0] - читання, fd[1] - запис
    if (pipe(fd) == -1) { perror("pipe"); exit(1); }

    pid_t p1 = fork();
    if (p1 == 0) {                   // перший дочірній: ls -l
        dup2(fd[1], STDOUT_FILENO);  // stdout -> канал
        close(fd[0]);
        close(fd[1]);
        execlp("ls", "ls", "-l", NULL);
        perror("execlp ls"); exit(1);
    }

    pid_t p2 = fork();
    if (p2 == 0) {                   // другий дочірній: grep .c
        dup2(fd[0], STDIN_FILENO);   // stdin <- канал
        close(fd[0]);
        close(fd[1]);
        execlp("grep", "grep", ".c", NULL);
        perror("execlp grep"); exit(1);
    }

    // батьківський: закриваємо свої копії дескрипторів
    close(fd[0]);
    close(fd[1]);

    waitpid(p1, NULL, 0);
    waitpid(p2, NULL, 0);

    printf("[Батьківський процес]: Конвеєр (PID %d | PID %d) успішно виконано.\n", p1, p2);
    return 0;
}