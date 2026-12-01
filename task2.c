// Завдання 2: потоки pthread, скасування потоку
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>

typedef struct {
    int id;
    const char *text;
} ThreadData;

void *worker(void *arg) {
    ThreadData *d = (ThreadData *)arg;
    for (int i = 1; i <= 3; i++) {
        printf("Потік %d: %s (рядок %d)\n", d->id, d->text, i);
        usleep(100000);
    }
    return NULL;                     // коректне завершення
}

void *infinite(void *arg) {
    (void)arg;
    while (1) {
        printf("Потік 4 працює і робить затримку...\n");
        sleep(rand() % 3 + 1);       // sleep - точка скасування
    }
    return NULL;
}

int main(void) {
    pthread_t t[4];
    ThreadData data[3] = {
        {1, "Перше текстове повідомлення"},
        {2, "Друге текстове повідомлення"},
        {3, "Третє текстове повідомлення"}
    };

    for (int i = 0; i < 3; i++)
        pthread_create(&t[i], NULL, worker, &data[i]);
    pthread_create(&t[3], NULL, infinite, NULL);

    sleep(2);
    printf("\n[Головний потік]: Минуло 2 секунди. Примусове скасування 4-го потоку (pthread_cancel)...\n");
    pthread_cancel(t[3]);

    for (int i = 0; i < 3; i++)
        pthread_join(t[i], NULL);

    void *status;
    pthread_join(t[3], &status);

    printf("\n--- Результат перевірки статусу 4-го потоку ---\n");
    if (status == PTHREAD_CANCELED)
        printf("[УСПІХ]: Статус 4-го потоку дорівнює PTHREAD_CANCELED.\n");
    else
        printf("[ПОМИЛКА]: Статус 4-го потоку НЕ дорівнює PTHREAD_CANCELED.\n");
    return 0;
}