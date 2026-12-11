#include "cachelab.h"

char mul_submit_desc[] = "Multiply submission";

void mul_submit(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    for (int i = 0; i < N; i += 3) {
        for (int j = 0; j < N; j += 4) {
            int sums[3][4] = {{0}};
            for (int k = 0; k < M; ++k) {
                int left[3];
                for (int r = 0; r < 3 && i + r < N; ++r)
                    left[r] = A[i + r][k];
                /* Reuse each B value across the output tile's rows. */
                for (int c = 0; c < 4 && j + c < N; ++c) {
                    int right = B[k][j + c];
                    for (int r = 0; r < 3 && i + r < N; ++r)
                        sums[r][c] += left[r] * right;
                }
            }
            /* C's initial contents are arbitrary. Write each result once. */
            for (int r = 0; r < 3 && i + r < N; ++r) {
                for (int c = 0; c < 4 && j + c < N; ++c)
                    C[i + r][j + c] = sums[r][c];
            }
        }
    }
}

char mul_desc[] = "Simple i-j-k multiply";

void mul(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < N; ++j) {
            int sum = 0;
            for (int k = 0; k < M; ++k)
                sum += A[i][k] * B[k][j];
            C[i][j] = sum;
        }
    }
}

void registerFunctions(void)
{
    registerMulFunction(mul_submit, mul_submit_desc);
    registerMulFunction(mul, mul_desc);
}

int is_mul(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < N; ++j) {
            int sum = 0;
            for (int k = 0; k < M; ++k)
                sum += A[i][k] * B[k][j];
            if (C[i][j] != sum)
                return 0;
        }
    }
    return 1;
}
