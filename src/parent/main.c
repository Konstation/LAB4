#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <semaphore.h>

#include "../shared.h"

int main(void) {

    char fileName[256];
    if (!fgets(fileName, sizeof(fileName), stdin)) {
        fprintf(stderr, "Error of read file name\n");
        return 1;
    }
    fileName[strcspn(fileName, "\n")] = '\0';

    int fd = open(fileName, O_RDONLY);
    if (fd == -1) {
        perror("open");
        return 1;
    }

    int shmFd = open(SHM_FILE, O_RDWR | O_CREAT | O_TRUNC, 0600);
    if (shmFd == -1) {
        perror("open shm file");
        close(fd);
        return 1;
    }
    if (ftruncate(shmFd, sizeof(shared_t)) == -1) {
        perror("ftruncate");
        close(shmFd);
        close(fd);
        return 1;
    }

    shared_t *sh = mmap(NULL, sizeof(shared_t),
                        PROT_READ | PROT_WRITE, MAP_SHARED, shmFd, 0);
    if (sh == MAP_FAILED) {
        perror("mmap");
        close(shmFd);
        close(fd);
        return 1;
    }

    if (sem_init(&sh->empty, 1, 1) == -1 || sem_init(&sh->full, 1, 0) == -1) {
        perror("sem_init");
        munmap(sh, sizeof(shared_t));
        close(shmFd);
        close(fd);
        return 1;
    }
    sh->state = 0;

    pid_t pid = fork();
    if (pid == -1) {
        perror("fork");
        return 1;
    }

    if (pid == 0) {
        if (dup2(fd, 0) == -1) {
            perror("dup2 stdin");
            _exit(1);
        }
        if (fd != 0) {
            close(fd);
        }
        char *argv[] = {"./child", NULL};
        execve("./child", argv, NULL);
        perror("execve");
        fflush(stderr);
        _exit(1);
    }

    close(fd);
    close(shmFd);

    int exitCode = 0;
    for (;;) {
        if (sem_wait(&sh->full) == -1) {
            perror("sem_wait");
            exitCode = 1;
            break;
        }
        if (sh->state == 2) {
            fputs(sh->buf, stdout);
            exitCode = 2;
            break;
        }
        if (sh->state == 1) {
            break;
        }
        fputs(sh->buf, stdout);
        fflush(stdout);
        sem_post(&sh->empty);
    }

    int status;
    if (waitpid(pid, &status, 0) == -1) {
        perror("waitpid");
        exitCode = 1;
    }

    sem_destroy(&sh->empty);
    sem_destroy(&sh->full);
    munmap(sh, sizeof(shared_t));
    unlink(SHM_FILE);

    return exitCode;
}
