/*
 * NHOM 10 - MO PHONG NHA HANG DA LUONG
 *
 * Mo ta:
 * - Khach hang tao don hang va dua vao hang doi.
 * - Nhan vien phuc vu lay don tu hang doi va xu ly.
 * - Nhieu luong truy cap hang doi duoc bao ve bang mutex.
 * - Condition variable giup nhan vien cho khi hang doi rong
 *   va khach hang cho khi hang doi day.
 *
 * Bien dich (Linux / macOS / moi truong co pthread):
 *   gcc nhom10.c -o nhom10 -pthread
 *
 * Chay:
 *   ./nhom10
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>

#define SO_KHACH_HANG 10
#define SO_NHAN_VIEN 3
#define KICH_THUOC_HANG_DOI 5

typedef struct {
    int ma_don;
    int ma_khach;
    int mon_an;
} DonHang;

typedef struct {
    DonHang du_lieu[KICH_THUOC_HANG_DOI];
    int dau;
    int cuoi;
    int so_luong;
} HangDoi;

/* Ten cac mon an trong nha hang */
const char *ten_mon[] = {
    "Pho bo",
    "Bun cha",
    "Com rang",
    "Banh cuon",
    "Ga ran",
    "Mi xao"
};

HangDoi hang_doi = { .dau = 0, .cuoi = 0, .so_luong = 0 };

pthread_mutex_t khoa_hang_doi = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t co_don_hang = PTHREAD_COND_INITIALIZER;
pthread_cond_t con_cho_trong = PTHREAD_COND_INITIALIZER;

int da_tao_xong_don = 0;
int tong_don_da_hoan_thanh = 0;

/* Them mot don hang vao hang doi */
void them_don_hang(DonHang don) {
    pthread_mutex_lock(&khoa_hang_doi);

    /* Neu hang doi day, khach hang cho den khi co cho trong */
    while (hang_doi.so_luong == KICH_THUOC_HANG_DOI) {
        printf("[Khach %02d] Hang doi day, dang cho...\n", don.ma_khach);
        pthread_cond_wait(&con_cho_trong, &khoa_hang_doi);
    }

    hang_doi.du_lieu[hang_doi.cuoi] = don;
    hang_doi.cuoi = (hang_doi.cuoi + 1) % KICH_THUOC_HANG_DOI;
    hang_doi.so_luong++;

    printf("[Khach %02d] Tao don #%02d: %s | Hang doi: %d/%d\n",
           don.ma_khach, don.ma_don, ten_mon[don.mon_an],
           hang_doi.so_luong, KICH_THUOC_HANG_DOI);

    /* Bao cho mot nhan vien biet da co don moi */
    pthread_cond_signal(&co_don_hang);
    pthread_mutex_unlock(&khoa_hang_doi);
}

/* Lay mot don hang ra khoi hang doi */
int lay_don_hang(DonHang *don, int ma_nhan_vien) {
    pthread_mutex_lock(&khoa_hang_doi);

    /* Cho neu chua co don va khach hang van co the tao them don */
    while (hang_doi.so_luong == 0 && !da_tao_xong_don) {
        pthread_cond_wait(&co_don_hang, &khoa_hang_doi);
    }

    /* Khong con don nao va khach hang da tao xong tat ca don */
    if (hang_doi.so_luong == 0 && da_tao_xong_don) {
        pthread_mutex_unlock(&khoa_hang_doi);
        return 0;
    }

    *don = hang_doi.du_lieu[hang_doi.dau];
    hang_doi.dau = (hang_doi.dau + 1) % KICH_THUOC_HANG_DOI;
    hang_doi.so_luong--;

    printf("[Nhan vien %d] Nhan don #%02d cua khach %02d: %s | Con lai: %d\n",
           ma_nhan_vien, don->ma_don, don->ma_khach,
           ten_mon[don->mon_an], hang_doi.so_luong);

    /* Bao cho khach hang biet hang doi da co cho trong */
    pthread_cond_signal(&con_cho_trong);
    pthread_mutex_unlock(&khoa_hang_doi);

    return 1;
}

/* Luong khach hang: tao mot don hang */
void *luong_khach_hang(void *arg) {
    int ma_khach = *(int *)arg;

    DonHang don;
    don.ma_khach = ma_khach;
    don.ma_don = ma_khach;
    don.mon_an = rand() % (sizeof(ten_mon) / sizeof(ten_mon[0]));

    them_don_hang(don);

    return NULL;
}

/* Luong nhan vien: lien tuc lay va xu ly don hang */
void *luong_nhan_vien(void *arg) {
    int ma_nhan_vien = *(int *)arg;
    DonHang don;

    while (lay_don_hang(&don, ma_nhan_vien)) {
        printf("[Nhan vien %d] Dang nau don #%02d...\n",
               ma_nhan_vien, don.ma_don);

        /* Mo phong thoi gian nau an */
        usleep((useconds_t)(500000 + rand() % 1000000));

        pthread_mutex_lock(&khoa_hang_doi);
        tong_don_da_hoan_thanh++;
        printf("[Nhan vien %d] Hoan thanh don #%02d! Tong da xong: %d\n",
               ma_nhan_vien, don.ma_don, tong_don_da_hoan_thanh);
        pthread_mutex_unlock(&khoa_hang_doi);
    }

    printf("[Nhan vien %d] Ket thuc ca lam.\n", ma_nhan_vien);
    return NULL;
}

int main(void) {
    pthread_t khach[SO_KHACH_HANG];
    pthread_t nhan_vien[SO_NHAN_VIEN];

    int ma_khach[SO_KHACH_HANG];
    int ma_nhan_vien[SO_NHAN_VIEN];

    srand((unsigned int)time(NULL));

    printf("========================================\n");
    printf("     MO PHONG NHA HANG - NHOM 10\n");
    printf("========================================\n");
    printf("So khach hang : %d\n", SO_KHACH_HANG);
    printf("So nhan vien  : %d\n", SO_NHAN_VIEN);
    printf("Suc chua hang doi: %d don\n\n", KICH_THUOC_HANG_DOI);

    /* Tao cac luong nhan vien truoc */
    for (int i = 0; i < SO_NHAN_VIEN; i++) {
        ma_nhan_vien[i] = i + 1;
        if (pthread_create(&nhan_vien[i], NULL,
                           luong_nhan_vien, &ma_nhan_vien[i]) != 0) {
            perror("Khong the tao luong nhan vien");
            return EXIT_FAILURE;
        }
    }

    /* Tao cac luong khach hang */
    for (int i = 0; i < SO_KHACH_HANG; i++) {
        ma_khach[i] = i + 1;
        if (pthread_create(&khach[i], NULL,
                           luong_khach_hang, &ma_khach[i]) != 0) {
            perror("Khong the tao luong khach hang");
            return EXIT_FAILURE;
        }

        /* Gian cach thoi diem khach den nha hang */
        usleep(200000);
    }

    /* Doi tat ca khach hang tao don xong */
    for (int i = 0; i < SO_KHACH_HANG; i++) {
        pthread_join(khach[i], NULL);
    }

    /* Bao cho nhan vien biet khong con khach nao tao don moi */
    pthread_mutex_lock(&khoa_hang_doi);
    da_tao_xong_don = 1;
    pthread_cond_broadcast(&co_don_hang);
    pthread_mutex_unlock(&khoa_hang_doi);

    /* Doi nhan vien xu ly het cac don con lai */
    for (int i = 0; i < SO_NHAN_VIEN; i++) {
        pthread_join(nhan_vien[i], NULL);
    }

    printf("\n========================================\n");
    printf("          KET QUA NHA HANG\n");
    printf("========================================\n");
    printf("Tong so don da tao       : %d\n", SO_KHACH_HANG);
    printf("Tong so don da hoan thanh: %d\n", tong_don_da_hoan_thanh);
    printf("Trang thai: Nha hang dong cua.\n");

    pthread_mutex_destroy(&khoa_hang_doi);
    pthread_cond_destroy(&co_don_hang);
    pthread_cond_destroy(&con_cho_trong);

    return 0;
}
