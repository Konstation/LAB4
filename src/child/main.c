#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <semaphore.h>

#include "../shared.h"

int main(void) {

    int shmFd = open(SHM_FILE, O_RDWR);
    if (shmFd == -1) {
        perror("open shm file");
        return 1;
    }

    shared_t *sh = mmap(NULL, sizeof(shared_t),
                        PROT_READ | PROT_WRITE, MAP_SHARED, shmFd, 0);
    if (sh == MAP_FAILED) {
        perror("mmap");
        close(shmFd);
        return 1;
    }
    close(shmFd);

    char cin[1024];
    while (fgets(cin, sizeof(cin), stdin)) {
        char *p = cin;
        char *end;
        long value;
        float result = 0.0f;
        int count = 0;
        int error = 0;

        while (1) {
            value = strtol(p, &end, 10);
            if (end == p) break;
            p = end;

            if (count == 0) {
                result = (float)value;
            } else {
                if (value == 0) {
                    error = 1;
                    break;
                }
                result /= (float)value;
            }
            count++;
        }

        if (error) {
            if (sem_wait(&sh->empty) == -1) {
                perror("sem_wait");
                return 1;
            }
            sh->state = 2;
            snprintf(sh->buf, BUF_SIZE, "Child: error of division zero\n");
            sem_post(&sh->full);
            return 2;
        }

        if (count >= 2) {
            if (sem_wait(&sh->empty) == -1) {
                perror("sem_wait");
                return 1;
            }
            snprintf(sh->buf, BUF_SIZE, "%f\n", result);
            sem_post(&sh->full);
        }
    }

    if (sem_wait(&sh->empty) == -1) {
        perror("sem_wait");
        return 1;
    }
    sh->state = 1;
    sem_post(&sh->full);

    munmap(sh, sizeof(shared_t));
    return 0;
}
