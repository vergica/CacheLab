#include "cachelab.h"

char transpose_submit_desc[] = "Transpose submission";

void transpose_submit(int M, int N, int A[N][M], int B[M][N])
{
    int scratch[8];
    if (M == 32 && N == 32) {
        for (int i = 0; i < N; i += 8) {
            for (int j = 0; j < M; j += 8) {
                for (int r = i; r < i + 8; ++r) {
                    for (int c = 0; c < 8; ++c)
                        scratch[c] = A[r][j + c];
                    for (int c = 0; c < 8; ++c)
                        B[j + c][r] = scratch[c];
                }
            }
        }
        return;
    }

    if (M == 64 && N == 64) {
        for (int i = 0; i < N; i += 8) {
            for (int j = 0; j < M; j += 8) {
                /* Finish the upper-left quadrant and stage the upper-right. */
                for (int r = 0; r < 4; ++r) {
                    for (int c = 0; c < 8; ++c)
                        scratch[c] = A[i + r][j + c];
                    for (int c = 0; c < 4; ++c) {
                        B[j + c][i + r] = scratch[c];
                        B[j + c][i + r + 4] = scratch[c + 4];
                    }
                }

                /* Exchange the staged values with the lower-left quadrant. */
                for (int c = 0; c < 4; ++c) {
                    for (int r = 0; r < 4; ++r)
                        scratch[r] = A[i + r + 4][j + c];
                    for (int r = 0; r < 4; ++r)
                        scratch[r + 4] = B[j + c][i + r + 4];
                    for (int r = 0; r < 4; ++r)
                        B[j + c][i + r + 4] = scratch[r];
                    for (int r = 0; r < 4; ++r)
                        B[j + c + 4][i + r] = scratch[r + 4];
                }

                for (int r = 4; r < 8; ++r) {
                    for (int c = 4; c < 8; ++c)
                        scratch[c - 4] = A[i + r][j + c];
                    for (int c = 4; c < 8; ++c)
                        B[j + c][i + r] = scratch[c - 4];
                }
            }
        }
        return;
    }

    /* A strip of output columns keeps each write run contiguous. */
    for (int i = 0; i < N; i += 14) {
        for (int j = 0; j < M; ++j) {
            for (int r = i; r < i + 14 && r < N; ++r)
                B[j][r] = A[r][j];
        }
    }
}

char trans_desc[] = "Simple row-wise scan transpose";

void trans(int M, int N, int A[N][M], int B[M][N])
{
    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < M; ++j)
            B[j][i] = A[i][j];
    }
}

void registerFunctions(void)
{
    registerTransFunction(transpose_submit, transpose_submit_desc);
    registerTransFunction(trans, trans_desc);
}

int is_transpose(int M, int N, int A[N][M], int B[M][N])
{
    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < M; ++j) {
            if (A[i][j] != B[j][i])
                return 0;
        }
    }
    return 1;
}
