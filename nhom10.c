
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>
#include <stdarg.h>

#define MAX_DISHES 100
#define MAX_CHEFS 20

// ===============================
// 1. KHAI BAO CAU TRUC DU LIEU
// ===============================

typedef struct {
    int id;
    char name[50];
    int cooking_time;
} Dish;

typedef struct {
    Dish *items[MAX_DISHES];
    int front, rear, size;
} Queue;

typedef struct {
    int id;
    int completed_count;
    int completed_ids[MAX_DISHES];
    double total_time;
} Chef;

// ===============================
// 2. BIEN DUNG CHUNG
// ===============================

Queue kitchen;

pthread_mutex_t queue_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t log_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t stats_mutex = PTHREAD_MUTEX_INITIALIZER;

FILE *log_file = NULL;

int total_completed = 0;

// ===============================
// 3. HAM GHI LOG
// ===============================

void log_message(const char *format, ...) {
    char message[512];
    char timestamp[30];

    time_t now = time(NULL);
    struct tm tm_now;
    localtime_r(&now, &tm_now);
    strftime(timestamp, sizeof(timestamp),
             "%H:%M:%S", &tm_now);

    va_list args;
    va_start(args, format);
    vsnprintf(message, sizeof(message), format, args);
    va_end(args);

    pthread_mutex_lock(&log_mutex);

    printf("[%s] %s\n", timestamp, message);

    if (log_file != NULL) {
        fprintf(log_file, "[%s] %s\n",
                timestamp, message);
        fflush(log_file);
    }

    pthread_mutex_unlock(&log_mutex);
}

// ===============================
// 4. CAC HAM QUAN LY QUEUE
// ===============================

void init_queue() {
    kitchen.front = 0;
    kitchen.rear = -1;
    kitchen.size = 0;
}

void enqueue(Dish *dish) {
    kitchen.rear = (kitchen.rear + 1) % MAX_DISHES;
    kitchen.items[kitchen.rear] = dish;
    kitchen.size++;
}

int dequeue(Dish **dish) {
    pthread_mutex_lock(&queue_mutex);

    if (kitchen.size == 0) {
        pthread_mutex_unlock(&queue_mutex);
        return 0;
    }

    *dish = kitchen.items[kitchen.front];

    kitchen.front = (kitchen.front + 1) % MAX_DISHES;
    kitchen.size--;

    pthread_mutex_unlock(&queue_mutex);

    return 1;
}

// ===============================
// 5. HAM XU LY CUA DAU BEP
// ===============================

void *chef_work(void *arg) {
    Chef *chef = (Chef *)arg;
    Dish *dish;

    while (dequeue(&dish)) {

        time_t start = time(NULL);

        log_message(
            "Dau bep %d dang nau %s (%d giay)",
            chef->id,
            dish->name,
            dish->cooking_time
        );

        // Mo phong thoi gian nau
        sleep(dish->cooking_time);

        time_t finish = time(NULL);

        double actual_time = difftime(finish, start);

        log_message(
            "Dau bep %d da hoan thanh %s!",
            chef->id,
            dish->name
        );

        // Cap nhat thong ke co bao ve Mutex
        pthread_mutex_lock(&stats_mutex);

        chef->completed_ids[chef->completed_count]
            = dish->id;

        chef->completed_count++;
        chef->total_time += actual_time;

        total_completed++;

        pthread_mutex_unlock(&stats_mutex);
    }

    log_message("Dau bep %d da het cong viec.", chef->id);

    return NULL;
}

// ===============================
// 6. TAO DANH SACH MON AN
// ===============================

void create_dishes(Dish dishes[], int n) {

    const char *names[] = {
        "Pho bo", "Bun cha", "Com rang",
        "Banh mi", "Mi xao", "Bun bo",
        "Ga ran", "Lau hai san", "Nem ran",
        "Com ga", "Banh cuon", "Bun rieu",
        "Ca kho", "Sup cua", "Pizza",
        "Hamburger", "Salad", "Mi cay",
        "Chao suon", "Banh xeo"
    };

    int name_count = 20;

    printf("\n===== DANH SACH MON AN =====\n");

    for (int i = 0; i < n; i++) {

        dishes[i].id = i + 1;

        strcpy(dishes[i].name,
               names[i % name_count]);

        dishes[i].cooking_time = rand() % 5 + 1;

        enqueue(&dishes[i]);

        printf("Ma: %02d | %-15s | %d giay\n",
               dishes[i].id,
               dishes[i].name,
               dishes[i].cooking_time);
    }
}

// ===============================
// 7. THONG KE KET QUA
// ===============================

void show_statistics(Chef chefs[], int n) {

    printf("\n");
    printf("====================================\n");
    printf("       BAO CAO NHA HANG\n");
    printf("====================================\n");

    for (int i = 0; i < n; i++) {

        printf("\nDau bep %d:\n", chefs[i].id);

        printf("So mon da nau: %d\n",
               chefs[i].completed_count);

        printf("Tong thoi gian nau: %.0f giay\n",
               chefs[i].total_time);

        printf("Danh sach mon:");

        for (int j = 0;
             j < chefs[i].completed_count; j++) {

            int id = chefs[i].completed_ids[j];

            printf(" %d", id);
        }

        printf("\n");
    }

    printf("\nTong so mon hoan thanh: %d\n",
           total_completed);

    printf("====================================\n");
}

// ===============================
// 8. HAM MAIN
// ===============================

int main() {

    int num_chefs, num_dishes;

    srand(time(NULL));

    printf("===== NHA HANG THUY TA =====\n");

    printf("Nhap so dau bep (1-20): ");
    if (scanf("%d", &num_chefs) != 1 ||
        num_chefs < 1 || num_chefs > MAX_CHEFS) {
        printf("So dau bep khong hop le!\n");
        return 1;
    }

    printf("Nhap so mon an (1-100): ");
    if (scanf("%d", &num_dishes) != 1 ||
        num_dishes < 1 || num_dishes > MAX_DISHES) {
        printf("So mon an khong hop le!\n");
        return 1;
    }

    // Mo file ghi nhat ky
    log_file = fopen("restaurant_log.txt", "w");

    if (log_file == NULL) {
        printf("Khong the tao file log!\n");
    }

    // Khoi tao Queue
    init_queue();

    // Tao danh sach mon an
    Dish dishes[MAX_DISHES];

    create_dishes(dishes, num_dishes);

    // Khai bao cac Thread
    pthread_t threads[MAX_CHEFS];
    Chef chefs[MAX_CHEFS];

    printf("\n===== BAT DAU CHE BIEN =====\n");

    // Khoi tao va chay cac dau bep
    int created = 0;

    for (int i = 0; i < num_chefs; i++) {

        memset(&chefs[i], 0, sizeof(Chef));
        chefs[i].id = i + 1;

        if (pthread_create(
                &threads[i],
                NULL,
                chef_work,
                &chefs[i]) != 0) {

            printf("Khong tao duoc thread %d!\n",
                   i + 1);
        } else {
            created++;
        }
    }

    // Cho tat ca Thread hoan thanh
    for (int i = 0; i < num_chefs; i++) {
        if (i < created) {
            pthread_join(threads[i], NULL);
        }
    }

    // Thong ke
    show_statistics(chefs, num_chefs);

    printf("\nTat ca mon an da duoc che bien xong!\n");

    if (log_file != NULL) {
        fclose(log_file);
    }

    pthread_mutex_destroy(&queue_mutex);
    pthread_mutex_destroy(&log_mutex);
    pthread_mutex_destroy(&stats_mutex);

    return 0;
}
