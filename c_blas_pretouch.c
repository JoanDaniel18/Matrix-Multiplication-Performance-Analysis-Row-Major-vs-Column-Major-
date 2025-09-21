// Guardar como c_blas_pretouch.c
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <stdint.h>
#include <string.h>
#include <cblas.h>
#include <sys/mman.h>    // madvise
#include <unistd.h>

static inline double now_sec() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

// xorshift64* – RNG rápido
static inline uint64_t xs64(uint64_t *s){
    uint64_t x = *s;
    x ^= x >> 12; x ^= x << 25; x ^= x >> 27;
    *s = x;
    return x * 0x2545F4914F6CDD1DULL;
}
static inline double rnd01(uint64_t *s){
    return (xs64(s) >> 11) * (1.0/9007199254740992.0);
}

// Reserva contigua (alineada)
static inline double* create_matrix(int n){
    void* p = NULL;
    if (posix_memalign(&p, 64, (size_t)n*(size_t)n*sizeof(double)) != 0) return NULL;
    return (double*)p;
}

// Generadores row-major (por defecto)
static inline void generate_A_row(double* A, int n, uint64_t *seed){
    for (size_t i = 0; i < (size_t)n*(size_t)n; ++i) A[i] = rnd01(seed);
}
static inline void generate_B_row(double* B, int n, uint64_t *seed){
    for (size_t i = 0; i < (size_t)n*(size_t)n; ++i) B[i] = rnd01(seed);
}

// Generadores column-major (para comparar)
static inline void generate_A_col(double* A, int n, uint64_t *seed){
    for (int j = 0; j < n; ++j)
        for (int i = 0; i < n; ++i)
            A[(size_t)j*(size_t)n + (size_t)i] = rnd01(seed);
}
static inline void generate_B_col(double* B, int n, uint64_t *seed){
    for (int j = 0; j < n; ++j)
        for (int i = 0; i < n; ++i)
            B[(size_t)j*(size_t)n + (size_t)i] = rnd01(seed);
}

// Pre-touch helper: madvise + touch one double per page
static inline void pretouch_pages(double *M, size_t bytes) {
    if (!M || bytes == 0) return;
    (void)madvise((void*)M, bytes, MADV_WILLNEED); // hint
    size_t page_bytes = (size_t)sysconf(_SC_PAGESIZE);
    size_t step = page_bytes / sizeof(double);
    if (step < 1) step = 1;
    volatile double tmp = 0.0;
    size_t elems = bytes / sizeof(double);
    for (size_t i = 0; i < elems; i += step) {
        tmp += M[i];
        M[i] = tmp;
    }
    (void)tmp;
}

int main(int argc, char **argv){
    int use_col = 0;
    if (argc > 1 && strcmp(argv[1], "col") == 0) use_col = 1;

    // Ajusta aquí si quieres otros tamaños
    int sizes[] = {2000};
    int num_sizes = sizeof(sizes)/sizeof(sizes[0]);

    for (int s = 0; s < num_sizes; ++s){
        int n = sizes[s];
        printf("n = %d\n", n);

        double* A = create_matrix(n);
        double* B = create_matrix(n);
        double* C = create_matrix(n);
        if (!A || !B || !C){
            fprintf(stderr, "Error: no se pudo reservar memoria.\n");
            free(A); free(B); free(C);
            continue;
        }

        uint64_t seedA = 0x12345678ULL ^ (uint64_t)n;
        uint64_t seedB = 0x9e3779b97f4a7c15ULL ^ ((uint64_t)n<<1);

        // GT(C): generar SOLO A (por consigna)
        double t0 = now_sec();
        if (!use_col) generate_A_row(A, n, &seedA);
        else generate_A_col(A, n, &seedA);
        double t1 = now_sec();
        double GT = t1 - t0;

        // Generar B (NO cuenta para GT)
        if (!use_col) generate_B_row(B, n, &seedB);
        else generate_B_col(B, n, &seedB);

        // PRE-TOUCH pages for A,B,C to avoid page faults during timed region
        size_t bytes = (size_t)n*(size_t)n*sizeof(double);
        pretouch_pages(A, bytes);
        pretouch_pages(B, bytes);
        pretouch_pages(C, bytes);

        // CT(CB): C = A * B usando BLAS (RowMajor or ColMajor)
        const double alpha = 1.0, beta = 0.0;
        double c0 = now_sec();
        if (!use_col) {
            cblas_dgemm(CblasRowMajor, CblasNoTrans, CblasNoTrans,
                        n, n, n, alpha,
                        A, n, B, n, beta, C, n);
        } else {
            cblas_dgemm(CblasColMajor, CblasNoTrans, CblasNoTrans,
                        n, n, n, alpha,
                        A, n, B, n, beta, C, n);
        }
        double c1 = now_sec();
        double CT = c1 - c0;

        // Memoria total (A, B, C)
        double mem_MB = 3.0 * (double)n * (double)n * (double)sizeof(double) / (1024.0*1024.0);

        printf("GT(CB): %.6f s, CT(CB): %.6f s, MEM: %.2f MB\n\n", GT, CT, mem_MB);

        free(A); free(B); free(C);
    }
    return 0;
}

