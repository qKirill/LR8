// Завдання 3: філософи, що обідають
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <unistd.h>
#include <time.h>
#include <pthread.h>

#define N 5
#define MEALS 5            
#define THINK_MIN 100      
#define THINK_MAX 150
#define EAT_MIN 100        
#define EAT_MAX 300
#define TIMEOUT_SEC 5      
#define ORDERED 0          
                          

pthread_mutex_t forks[N];                             
pthread_mutex_t log_mutex = PTHREAD_MUTEX_INITIALIZER; 
char state[N + 1];                                     


void log_event(int fork, char c, const char *fmt, ...) {
    struct timespec ts;
    struct tm tm;
    clock_gettime(CLOCK_REALTIME, &ts);
    localtime_r(&ts.tv_sec, &tm);

    pthread_mutex_lock(&log_mutex);
    if (fork > 0) state[fork - 1] = c;

    printf("%02d:%02d:%02d.%03ld ", tm.tm_hour, tm.tm_min, tm.tm_sec, ts.tv_nsec / 1000000);
    va_list args;
    va_start(args, fmt);
    vprintf(fmt, args);
    va_end(args);
    printf("\nСтан виделок %s\n", state);
    fflush(stdout);
    pthread_mutex_unlock(&log_mutex);
}

void rand_sleep(int min_ms, int max_ms, unsigned *seed) {
    usleep((min_ms + rand_r(seed) % (max_ms - min_ms + 1)) * 1000);
}

int take_fork(int phil, int fork, const char *side) {
    if (pthread_mutex_trylock(&forks[fork - 1]) != 0) {
        log_event(0, 0, "Філософ %d не зміг узяти виделку %d (%s).", phil, fork, side);
        struct timespec deadline;
        clock_gettime(CLOCK_REALTIME, &deadline);
        deadline.tv_sec += TIMEOUT_SEC;
        if (pthread_mutex_timedlock(&forks[fork - 1], &deadline) != 0)
            return -1;
    }
    log_event(fork, 'X', "Філософ %d узяв виделку %d (%s).", phil, fork, side);
    return 0;
}

void put_fork(int phil, int fork, const char *side) {
    pthread_mutex_unlock(&forks[fork - 1]);
    log_event(fork, 'O', "Філософ %d поклав виделку %d (%s).", phil, fork, side);
}

void *philosopher(void *arg) {
    int id = *(int *)arg;                
    int left = id, right = id % N + 1;    
    unsigned seed = time(NULL) + id;

    int first = left, second = right;
    const char *side1 = "ліву", *side2 = "праву";
    if (ORDERED && right < left) {        
        first = right;  side1 = "праву";
        second = left;  side2 = "ліву";
    }

    for (int meal = 0; meal < MEALS; meal++) {
        log_event(0, 0, "Філософ %d почав думати.", id);
        rand_sleep(THINK_MIN, THINK_MAX, &seed);

        if (take_fork(id, first, side1) != 0) {
            log_event(0, 0, "Філософ %d заснув (не дочекався виделки).", id);
            return NULL;
        }
        usleep(100000);                  
        if (take_fork(id, second, side2) != 0) {
            put_fork(id, first, side1);
            log_event(0, 0, "Філософ %d заснув (не дочекався виделки).", id);
            return NULL;
        }

        log_event(0, 0, "Філософ %d почав їсти.", id);
        rand_sleep(EAT_MIN, EAT_MAX, &seed);

        put_fork(id, first, side1);
        put_fork(id, second, side2);
        log_event(0, 0, "Філософ %d закінчив їсти і поклав обидві виделки.", id);
    }
    log_event(0, 0, "Філософ %d наївся (лапша закінчилась).", id);
    return NULL;
}

int main(void) {
    pthread_t th[N];
    int ids[N];

    for (int i = 0; i < N; i++) {
        pthread_mutex_init(&forks[i], NULL);
        state[i] = 'O';
    }
    state[N] = '\0';

    for (int i = 0; i < N; i++) {
        ids[i] = i + 1;
        pthread_create(&th[i], NULL, philosopher, &ids[i]);
    }
    for (int i = 0; i < N; i++)
        pthread_join(th[i], NULL);
    return 0;
}