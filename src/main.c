#include <stdio.h>
#include <stdlib.h>
#include <windows.h>
#include "conv.h"

int main(int argc, char *argv[]) {
    if (argc < 4) {
        printf("Использование: %s <input_file> <num_threads> <num_iterations>\n", argv[0]);
        return 1;
    }

    const char *filename = argv[1];
    int num_threads = atoi(argv[2]);
    int num_iter = atoi(argv[3]);

    Matrix *kernel;
    Matrix *src_matrix = read_matrix_from_file(filename, &kernel);
    
    Matrix *current_erosion = create_matrix(src_matrix->rows, src_matrix->cols);
    Matrix *temp_erosion = create_matrix(src_matrix->rows, src_matrix->cols);
    copy_matrix(current_erosion, src_matrix);
    
    Matrix *current_dilation = create_matrix(src_matrix->rows, src_matrix->cols);
    Matrix *temp_dilation = create_matrix(src_matrix->rows, src_matrix->cols);
    copy_matrix(current_dilation, src_matrix);
    
    Matrix *erosion_result = create_matrix(src_matrix->rows, src_matrix->cols);
    Matrix *dilation_result = create_matrix(src_matrix->rows, src_matrix->cols);

    DWORD start = GetTickCount64();

    for (int iter = 0; iter < num_iter; iter++) {
        HANDLE *threads = malloc(num_threads * sizeof(HANDLE));
        ThreadData *thread_data = malloc(num_threads * sizeof(ThreadData));

        for (int t = 0; t < num_threads; t++) {
            thread_data[t].src = current_erosion;
            thread_data[t].dst = temp_erosion;
            thread_data[t].kernel = kernel;
            thread_data[t].thread_id = t; 
            thread_data[t].num_threads = num_threads;
            threads[t] = CreateThread(NULL, 0, thread_func, &thread_data[t], 0, NULL);
        }

        WaitForMultipleObjects(num_threads, threads, TRUE, INFINITE);

        for (int t = 0; t < num_threads; t++)
            CloseHandle(threads[t]);
        free(threads);
        free(thread_data);

        copy_matrix(current_erosion, temp_erosion);
    }
    copy_matrix(erosion_result, current_erosion);

    for (int iter = 0; iter < num_iter; iter++) {
        HANDLE *threads = malloc(num_threads * sizeof(HANDLE));
        ThreadData *thread_data = malloc(num_threads * sizeof(ThreadData));

        for (int t = 0; t < num_threads; t++) {
            thread_data[t].src = current_dilation;
            thread_data[t].dst = temp_dilation;
            thread_data[t].kernel = kernel;
            thread_data[t].thread_id = t + num_threads; 
            thread_data[t].num_threads = num_threads;
            threads[t] = CreateThread(NULL, 0, thread_func, &thread_data[t], 0, NULL);
        }

        WaitForMultipleObjects(num_threads, threads, TRUE, INFINITE);

        for (int t = 0; t < num_threads; t++)
            CloseHandle(threads[t]);
        free(threads);
        free(thread_data);

        copy_matrix(current_dilation, temp_dilation);
    }
    copy_matrix(dilation_result, current_dilation);
    
    DWORD end = GetTickCount64();
    printf("Время выполнения (для обоих фильтров): %llu мс\n", end - start);


    if (src_matrix->rows < 50) {
        printf("\nРезультат ЭРОЗИИ после %d итераций:\n", num_iter);
        for (int i = 0; i < src_matrix->rows; i++) {
            for (int j = 0; j < src_matrix->cols; j++)
                printf("%6.2lf ", erosion_result->data[i][j]);
            printf("\n");
        }
        
        printf("\nРезультат НАРАЩИВАНИЯ после %d итераций:\n", num_iter);
        for (int i = 0; i < src_matrix->rows; i++) {
            for (int j = 0; j < src_matrix->cols; j++)
                printf("%6.2lf ", dilation_result->data[i][j]);
            printf("\n");
        }
    }

    free_matrix(src_matrix);
    free_matrix(kernel);
    free_matrix(erosion_result);
    free_matrix(dilation_result);
    free_matrix(current_erosion);
    free_matrix(temp_erosion);
    free_matrix(current_dilation);
    free_matrix(temp_dilation);
    
    return 0;
}