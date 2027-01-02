#include "common.h"
#include "../simd/simd.h"

#if V_SIMD && (!defined(DOUBLE_T) || V_SIMD_F64)
#define USIMD_MM_HAS_SIMD 1
#ifdef DOUBLE_T
#define USIMD_MM_VEC v_f64
#define USIMD_MM_STEP v_nlanes_f64
#define USIMD_MM_ZERO v_zero_f64
#define USIMD_MM_LOAD v_load_f64
#define USIMD_MM_MULADD v_muladd_f64
#define USIMD_MM_ADD v_add_f64
#define USIMD_MM_SUM v_sum_f64
#else
#define USIMD_MM_VEC v_f32
#define USIMD_MM_STEP v_nlanes_f32
#define USIMD_MM_ZERO v_zero_f32
#define USIMD_MM_LOAD v_load_f32
#define USIMD_MM_MULADD v_muladd_f32
#define USIMD_MM_ADD v_add_f32
#define USIMD_MM_SUM v_sum_f32
#endif
#else
#define USIMD_MM_HAS_SIMD 0
#endif

static inline void usimd_mm_dot1x1(const FLOAT_T *a, const FLOAT_T *b, FLOAT_T *c, int K)
{
    int k = 0;
    FLOAT_T sum = 0.0;
#if USIMD_MM_HAS_SIMD
    const int vstep = USIMD_MM_STEP;
    const int unrollx4 = K & (-vstep * 4);
    const int unrollx = K & -vstep;
    USIMD_MM_VEC vresult0 = USIMD_MM_ZERO();
    USIMD_MM_VEC vresult1 = USIMD_MM_ZERO();
    USIMD_MM_VEC vresult2 = USIMD_MM_ZERO();
    USIMD_MM_VEC vresult3 = USIMD_MM_ZERO();
    for (; k < unrollx4; k += vstep * 4)
    {
        USIMD_MM_VEC va0 = USIMD_MM_LOAD(a + k);
        USIMD_MM_VEC vb0 = USIMD_MM_LOAD(b + k);
        USIMD_MM_VEC va1 = USIMD_MM_LOAD(a + k + vstep);
        USIMD_MM_VEC vb1 = USIMD_MM_LOAD(b + k + vstep);
        USIMD_MM_VEC va2 = USIMD_MM_LOAD(a + k + vstep * 2);
        USIMD_MM_VEC vb2 = USIMD_MM_LOAD(b + k + vstep * 2);
        USIMD_MM_VEC va3 = USIMD_MM_LOAD(a + k + vstep * 3);
        USIMD_MM_VEC vb3 = USIMD_MM_LOAD(b + k + vstep * 3);
        vresult0 = USIMD_MM_MULADD(va0, vb0, vresult0);
        vresult1 = USIMD_MM_MULADD(va1, vb1, vresult1);
        vresult2 = USIMD_MM_MULADD(va2, vb2, vresult2);
        vresult3 = USIMD_MM_MULADD(va3, vb3, vresult3);
    }
    vresult0 = USIMD_MM_ADD(USIMD_MM_ADD(vresult0, vresult1), USIMD_MM_ADD(vresult2, vresult3));
    for (; k < unrollx; k += vstep)
    {
        vresult0 = USIMD_MM_MULADD(USIMD_MM_LOAD(a + k), USIMD_MM_LOAD(b + k), vresult0);
    }
    sum = USIMD_MM_SUM(vresult0);
#endif
    for (; k < K; k++)
    {
        sum += a[k] * b[k];
    }
    *c += sum;
}

static inline void usimd_mm_tile4x2(FLOAT_T **matrix_a, FLOAT_T **matrix_b,
                                    FLOAT_T **result_matrix, int i, int j, int K)
{
    const FLOAT_T *a0 = matrix_a[i];
    const FLOAT_T *a1 = matrix_a[i + 1];
    const FLOAT_T *a2 = matrix_a[i + 2];
    const FLOAT_T *a3 = matrix_a[i + 3];
    const FLOAT_T *b0 = matrix_b[j];
    const FLOAT_T *b1 = matrix_b[j + 1];
    int k = 0;
    FLOAT_T s00 = 0.0, s01 = 0.0;
    FLOAT_T s10 = 0.0, s11 = 0.0;
    FLOAT_T s20 = 0.0, s21 = 0.0;
    FLOAT_T s30 = 0.0, s31 = 0.0;
#if USIMD_MM_HAS_SIMD
    const int vstep = USIMD_MM_STEP;
    const int unrollx = K & -vstep;
    USIMD_MM_VEC c00 = USIMD_MM_ZERO(), c01 = USIMD_MM_ZERO();
    USIMD_MM_VEC c10 = USIMD_MM_ZERO(), c11 = USIMD_MM_ZERO();
    USIMD_MM_VEC c20 = USIMD_MM_ZERO(), c21 = USIMD_MM_ZERO();
    USIMD_MM_VEC c30 = USIMD_MM_ZERO(), c31 = USIMD_MM_ZERO();
    for (; k < unrollx; k += vstep)
    {
        USIMD_MM_VEC vb0 = USIMD_MM_LOAD(b0 + k);
        USIMD_MM_VEC vb1 = USIMD_MM_LOAD(b1 + k);
        USIMD_MM_VEC va = USIMD_MM_LOAD(a0 + k);
        c00 = USIMD_MM_MULADD(va, vb0, c00);
        c01 = USIMD_MM_MULADD(va, vb1, c01);
        va = USIMD_MM_LOAD(a1 + k);
        c10 = USIMD_MM_MULADD(va, vb0, c10);
        c11 = USIMD_MM_MULADD(va, vb1, c11);
        va = USIMD_MM_LOAD(a2 + k);
        c20 = USIMD_MM_MULADD(va, vb0, c20);
        c21 = USIMD_MM_MULADD(va, vb1, c21);
        va = USIMD_MM_LOAD(a3 + k);
        c30 = USIMD_MM_MULADD(va, vb0, c30);
        c31 = USIMD_MM_MULADD(va, vb1, c31);
    }
    s00 = USIMD_MM_SUM(c00);
    s01 = USIMD_MM_SUM(c01);
    s10 = USIMD_MM_SUM(c10);
    s11 = USIMD_MM_SUM(c11);
    s20 = USIMD_MM_SUM(c20);
    s21 = USIMD_MM_SUM(c21);
    s30 = USIMD_MM_SUM(c30);
    s31 = USIMD_MM_SUM(c31);
#endif
    for (; k < K; k++)
    {
        FLOAT_T fb0 = b0[k];
        FLOAT_T fb1 = b1[k];
        FLOAT_T fa0 = a0[k];
        FLOAT_T fa1 = a1[k];
        FLOAT_T fa2 = a2[k];
        FLOAT_T fa3 = a3[k];
        s00 += fa0 * fb0;
        s01 += fa0 * fb1;
        s10 += fa1 * fb0;
        s11 += fa1 * fb1;
        s20 += fa2 * fb0;
        s21 += fa2 * fb1;
        s30 += fa3 * fb0;
        s31 += fa3 * fb1;
    }
    result_matrix[i][j] += s00;
    result_matrix[i][j + 1] += s01;
    result_matrix[i + 1][j] += s10;
    result_matrix[i + 1][j + 1] += s11;
    result_matrix[i + 2][j] += s20;
    result_matrix[i + 2][j + 1] += s21;
    result_matrix[i + 3][j] += s30;
    result_matrix[i + 3][j + 1] += s31;
}

static void usimd_mm_t_simd_range(FLOAT_T **matrix_a, FLOAT_T **matrix_b,
                                  FLOAT_T **result_matrix, int i_start, int i_end,
                                  int N, int K)
{
    if (i_start >= i_end || N <= 0 || K <= 0)
    {
        return;
    }
    /* Tile columns of B^T into cache-resident panels of 32 rows. */
    const int jb_step = 32;
    for (int jb = 0; jb < N; jb += jb_step)
    {
        int j_end = jb + jb_step < N ? jb + jb_step : N;
        int i = i_start;
        for (; i + 4 <= i_end; i += 4)
        {
            int j = jb;
            for (; j + 2 <= j_end; j += 2)
            {
                usimd_mm_tile4x2(matrix_a, matrix_b, result_matrix, i, j, K);
            }
            for (; j < j_end; j++)
            {
                usimd_mm_dot1x1(matrix_a[i], matrix_b[j], &result_matrix[i][j], K);
                usimd_mm_dot1x1(matrix_a[i + 1], matrix_b[j], &result_matrix[i + 1][j], K);
                usimd_mm_dot1x1(matrix_a[i + 2], matrix_b[j], &result_matrix[i + 2][j], K);
                usimd_mm_dot1x1(matrix_a[i + 3], matrix_b[j], &result_matrix[i + 3][j], K);
            }
        }
        for (; i < i_end; i++)
        {
            for (int j = jb; j < j_end; j++)
            {
                usimd_mm_dot1x1(matrix_a[i], matrix_b[j], &result_matrix[i][j], K);
            }
        }
    }
}

void chunked_mm_simd(FLOAT_T **matrix_a, FLOAT_T **matrix_b, FLOAT_T **result_matrix,
                     int M, int N, int K, int chunk, int n_chunks)
{
    int i_start = chunk * (M / n_chunks);
    int i_end = (chunk + 1) * (M / n_chunks);
    usimd_mm_t_simd_range(matrix_a, matrix_b, result_matrix, i_start, i_end, N, K);
}

/* matrix_b is transposed, accelerate through manully SIMD optimzation and multiple thread openmp
  1024x1024: 
        -O3: 
            float:
                no flag: 7.35 MFlops   0.570316 sec
                no auto-vectorization: 2.50 MFlops   1.679677 sec
                SSE2 manual-vectorization: 17.21 MFlops   0.243752 sec
                SSE3 manual-vectorization: 17.44 MFlops   0.240529 sec
                AVX2 auto-vectorization: 19.88 MFlops   0.210939 sec
            double:
                no flag: 9.29 MFlops   0.451565 sec
                no auto-vectorization: 2.51 MFlops   1.673892 sec
                SSE2 manual-vectorization: 0.84 MFlops   4.983339 sec
                SSE3 manual-vectorization: 7.65 MFlops   0.548441 sec
                AVX2 manual-vectorization: 8.28 MFlops   0.506253 sec
   Conclusion: multiple thread openmp is not useful combined with SIMD technique
   about half performance is lost after the multi-thread.
*/
void usimd_matrixmul_t_mp_simd(FLOAT_T **matrix_a, FLOAT_T **matrix_b, FLOAT_T **result_matrix,
                               int M, int N, int K)
{
#pragma omp parallel for
    for (int chunk = 0; chunk < 4; chunk++)
    {
        chunked_mm_simd(matrix_a, matrix_b, result_matrix, M, N, K, chunk, 4);
    }
}

/* matrix_b is transposed, accelerate through manully SIMD optimzation
  1024x1024: 
        -O3: 
            float:
                no flag: 19.63 MFlops   0.213680 sec
                no auto-vectorization: 2.50 MFlops   1.679677 sec
                SSE2 manual-vectorization: 17.31 MFlops   0.242294 sec
                SSE3 manual-vectorization: 17.62 MFlops   0.237998 sec
                AVX2 auto-vectorization: 18.73 MFlops   0.223934 sec
            double:
                no flag: 9.20 MFlops   0.455877 sec
                no auto-vectorization: 2.51 MFlops   1.673892 sec
                SSE2 manual-vectorization: 0.85 MFlops   4.913763 sec
                SSE3 manual-vectorization: 7.81 MFlops   0.536739 sec
                AVX2 manual-vectorization: 8.85 MFlops   0.473846 sec
   Conclusion: USIMD is really useful if -O3 is not specified, The performance is competitive when -O3 is opened.
   (SSE2 is the special case, which have side effect.)
*/
void usimd_matrixmul_t_simd(FLOAT_T **matrix_a, FLOAT_T **matrix_b, FLOAT_T **result_matrix,
                            int M, int N, int K)
{
    usimd_mm_t_simd_range(matrix_a, matrix_b, result_matrix, 0, M, N, K);
}

#undef USIMD_MM_HAS_SIMD
#ifdef USIMD_MM_VEC
#undef USIMD_MM_VEC
#undef USIMD_MM_STEP
#undef USIMD_MM_ZERO
#undef USIMD_MM_LOAD
#undef USIMD_MM_MULADD
#undef USIMD_MM_ADD
#undef USIMD_MM_SUM
#endif

void chunked_mm(FLOAT_T **matrix_a, FLOAT_T **matrix_b, FLOAT_T **result_matrix,
                int M, int N, int K, int chunk, int n_chunks)
{
    for (int i = chunk * (M / n_chunks); i < (chunk + 1) * (M / n_chunks); i++)
    {
        for (int j = 0; j < N; j++)
        {
            for (int k = 0; k < K; k++)
            {
                result_matrix[i][j] += matrix_a[i][k] * matrix_b[k][j];
            }
        }
    }
}

/* openmp multithread optimize
   1024x1024: 
        -O4 -fopenmp: 
            no flag: 7.14 MFlops   0.587229 sec
            no auto-vectorization: 7.12 MFlops   0.589066 sec
            SSE auto-vectorization: 6.97 MFlops   0.601566 sec
            AVX auto-vectorization: 6.58 MFlops   0.637504 sec
*/
void usimd_matrixmul_mp(FLOAT_T **matrix_a, FLOAT_T **matrix_b, FLOAT_T **result_matrix,
                        int M, int N, int K)
{
#pragma omp parallel for
    for (int chunk = 0; chunk < 4; chunk++)
    {
        chunked_mm(matrix_a, matrix_b, result_matrix, M, N, K, chunk, 4);
    }
}

/* matrix_b is transposed, openmp multithread optimize
  1024x1024: 
        -O4 -fopenmp: 
            no flag: 6.41 MFlops   0.654692 sec
            no auto-vectorization: 6.33 MFlops   0.662504 sec
            SSE auto-vectorization: 6.16 MFlops   0.681254 sec
            AVX auto-vectorization: 6.44 MFlops   0.651567 sec
*/
void usimd_matrixmul_t_mp(FLOAT_T **matrix_a, FLOAT_T **matrix_b, FLOAT_T **result_matrix,
                          int M, int N, int K)
{
#pragma omp parallel for
    for (int i = 0; i < M; i++)
    {
        for (int j = 0; j < N; j++)
        {
            for (int k = 0; k < K; k++)
            {
                result_matrix[i][j] += matrix_a[i][k] * matrix_b[j][k];
            }
        }
    }
}

/* matrix_b is transposed, accelerate through fast memory access
  1024x1024: 
        -O4: 
            no flag: 19.31 MFlops   0.217188 sec
            no auto-vectorization: 2.50 MFlops   1.679677 sec
            SSE auto-vectorization: 19.59 MFlops   0.214063 sec
            AVX auto-vectorization: 19.45 MFlops   0.215625 sec
*/
void usimd_matrixmul_t(FLOAT_T **matrix_a, FLOAT_T **matrix_b, FLOAT_T **result_matrix,
                       int M, int N, int K)
{
    for (int i = 0; i < M; i++)
    {
        for (int j = 0; j < N; j++)
        {
            for (int k = 0; k < K; k++)
            {
                result_matrix[i][j] += matrix_a[i][k] * matrix_b[j][k];
            }
        }
    }
}

/* normal matrix multiplition
  1024x1024: 
        -O2: 2.18 MFlops   1.920264 sec
        -O4: 
            no flag: 3.62 MFlops   1.159844 sec
            no auto-vectorization: 2.20 MFlops   1.909180 sec
            SSE auto-vectorization: 3.66 MFlops   1.146838 sec
            AVX auto-vectorization: 3.71 MFlops   1.131227 sec
*/
void usimd_matrixmul_normal(FLOAT_T **matrix_a, FLOAT_T **matrix_b, FLOAT_T **result_matrix,
                            int M, int N, int K)
{
    for (int i = 0; i < M; i++)
    { // iterate over rows of matrix A/result matrix
        for (int j = 0; j < N; j++)
        { // iterate over columns matrix B/result matrix
            for (int k = 0; k < K; k++)
            { // iterate over columns of matrix A and rows of matrix B
                result_matrix[i][j] += matrix_a[i][k] * matrix_b[k][j];
            }
        }
    }
}