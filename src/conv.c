#include <stdio.h>
#include <stdlib.h>
#include <float.h> 
#include <windows.h>
#include "conv.h"


Matrix *create_matrix(int rows, int cols) {
    Matrix *m = malloc(sizeof(Matrix));
    if (!m) exit(1);
    m->rows = rows;
    m->cols = cols;
    m->data = malloc(rows * sizeof(double *));
    if (!m->data) exit(1);
    for (int i = 0; i < rows; i++) {
        m->data[i] = calloc(cols, sizeof(double));
        if (!m->data[i]) exit(1);
    }
    return m;
}

void free_matrix(Matrix *m) {
    for (int i = 0; i < m->rows; i++)
        free(m->data[i]);
    free(m->data);
    free(m);
}

void copy_matrix(Matrix *dst, Matrix *src) {
    for (int i = 0; i < src->rows; i++)
        for (int j = 0; j < src->cols; j++)
            dst->data[i][j] = src->data[i][j];
}

Matrix *read_matrix_from_file(const char *filename, Matrix **kernel) {
    FILE *f = fopen(filename, "r");
    if (!f) {
        printf("Ошибка открытия файла %s\n", filename);
        exit(1);
    }

    int r, c;
    if (fscanf(f, "%d %d", &r, &c) != 2) { fclose(f); exit(1); }
    Matrix *m = create_matrix(r, c);
    for (int i = 0; i < r; i++)
        for (int j = 0; j < c; j++)
            if (fscanf(f, "%lf", &m->data[i][j]) != 1) { fclose(f); exit(1); }

    int kr;
    if (fscanf(f, "%d", &kr) != 1) { fclose(f); exit(1); }
    *kernel = create_matrix(kr, kr);
    for (int i = 0; i < kr; i++)
        for (int j = 0; j < kr; j++)
            if (fscanf(f, "%lf", &((*kernel)->data[i][j])) != 1) { fclose(f); exit(1); }

    fclose(f);
    return m;
}


DWORD WINAPI thread_func(LPVOID param) {
    ThreadData *data = (ThreadData *)param;
    
    // 0 до num_threads - 1: ЭРОЗИЯ
    // num_threads до 2*num_threads - 1: НАРАЩИВАНИЕ
    if (data->thread_id < data->num_threads) {
        apply_erosion(data->src, data->dst, data->kernel, data->thread_id, data->num_threads);
    } else {
        // Вычисляем ID потока для Наращивания
        int dilation_thread_id = data->thread_id - data->num_threads;
        apply_dilation(data->src, data->dst, data->kernel, dilation_thread_id, data->num_threads);
    }
    return 0;
}

// Функция: Наращивание (Dilation) - ищет максимум в окрестности
void apply_dilation(Matrix *src, Matrix *dst, Matrix *kernel, int thread_id, int num_threads) {
    int k_center = kernel->rows / 2;
    int rows_per_thread = src->rows / num_threads;
    int start_row = thread_id * rows_per_thread;
    int end_row = (thread_id == num_threads - 1) ? src->rows : start_row + rows_per_thread;

    for (int i = start_row; i < end_row; i++) {
        for (int j = 0; j < src->cols; j++) {
            double max_val = -DBL_MAX; 
            int element_counted = 0;
            
            for (int ki = 0; ki < kernel->rows; ki++) {
                for (int kj = 0; kj < kernel->cols; kj++) {
                    int ni = i + ki - k_center;
                    int nj = j + kj - k_center;
                    
                    if (ni >= 0 && nj >= 0 && ni < src->rows && nj < src->cols && kernel->data[ki][kj] != 0.0) {
                        if (src->data[ni][nj] > max_val) {
                            max_val = src->data[ni][nj];
                        }
                        element_counted = 1;
                    }
                }
            }
            dst->data[i][j] = (element_counted) ? max_val : src->data[i][j];
        }
    }
}

// Функция: Эрозия (Erosion) - ищет минимум в окрестности
void apply_erosion(Matrix *src, Matrix *dst, Matrix *kernel, int thread_id, int num_threads) {
    int k_center = kernel->rows / 2;
    int rows_per_thread = src->rows / num_threads;
    int start_row = thread_id * rows_per_thread;
    int end_row = (thread_id == num_threads - 1) ? src->rows : start_row + rows_per_thread;

    for (int i = start_row; i < end_row; i++) {
        for (int j = 0; j < src->cols; j++) {
            double min_val = DBL_MAX; 
            int element_counted = 0;
            
            for (int ki = 0; ki < kernel->rows; ki++) {
                for (int kj = 0; kj < kernel->cols; kj++) {
                    int ni = i + ki - k_center;
                    int nj = j + kj - k_center;
                    
                    if (ni >= 0 && nj >= 0 && ni < src->rows && nj < src->cols && kernel->data[ki][kj] != 0.0) {
                        if (src->data[ni][nj] < min_val) {
                            min_val = src->data[ni][nj];
                        }
                        element_counted = 1;
                    }
                }
            }
            dst->data[i][j] = (element_counted) ? min_val : src->data[i][j];
        }
    }
}