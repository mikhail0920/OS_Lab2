#ifndef CONVOLUTION_H
#define CONVOLUTION_H

#include <windows.h>

typedef struct {
    int rows;
    int cols;
    double **data;
} Matrix;

typedef struct {
    Matrix *src;
    Matrix *dst;
    Matrix *kernel;
    int thread_id;
    int num_threads;
} ThreadData;

Matrix *read_matrix_from_file(const char *filename, Matrix **kernel);
Matrix *create_matrix(int rows, int cols);
void free_matrix(Matrix *m);

void apply_erosion(Matrix *src, Matrix *dst, Matrix *kernel, int thread_id, int num_threads);
void apply_dilation(Matrix *src, Matrix *dst, Matrix *kernel, int thread_id, int num_threads);

void copy_matrix(Matrix *dst, Matrix *src);

DWORD WINAPI thread_func(LPVOID param);

#endif