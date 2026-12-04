// lapack_fallback.cpp
//
// OpenSees' Matrix class calls three LAPACK routines:
//   dgetrf  LU factorisation with partial pivoting      (A = P L U)
//   dgetri  inverse of A from its LU factors
//   dgesv   solve A X = B (factorise + substitute)
//
// On Linux and macOS a real LAPACK is almost always available and the build
// uses it. On Windows there is often no LAPACK at hand, so this file provides
// small, plain C++ versions of exactly these three routines with the same
// calling convention (column-major storage, 1-based pivot indices, Fortran
// style pointer arguments, `info` return code).
//
// It is only compiled when CMake cannot find a LAPACK library, or when you
// force it with -DWOOD_OPENSEES_LAPACK_FALLBACK=ON. The test
// tests/test_lapack_fallback.cpp checks it against hand-solved systems.
//
// The matrices OpenSees inverts this way are small (element-level 6x6, 12x12,
// 24x24, ...), so a straightforward O(n^3) implementation is fine.

#include <cmath>
#include <utility>
#include <vector>

namespace {

// Element (i, j) of a column-major matrix with leading dimension lda.
inline double &at(double *a, int lda, int i, int j) { return a[i + static_cast<long>(j) * lda]; }

// LU factorisation with partial (row) pivoting, in place.
// On return the strictly lower part of A holds L (unit diagonal implied),
// the upper part holds U, and ipiv[k] (1-based) is the row swapped with row k.
int lu_factor(int m, int n, double *a, int lda, int *ipiv)
{
    int info = 0;
    const int kmax = m < n ? m : n;
    for (int k = 0; k < kmax; ++k) {
        // 1) choose the pivot: the largest |a(i,k)| for i >= k
        int p = k;
        double best = std::fabs(at(a, lda, k, k));
        for (int i = k + 1; i < m; ++i) {
            const double v = std::fabs(at(a, lda, i, k));
            if (v > best) {
                best = v;
                p = i;
            }
        }
        ipiv[k] = p + 1;

        // 2) a zero pivot means the matrix is singular; LAPACK reports the
        //    first such column and keeps going.
        if (at(a, lda, p, k) == 0.0) {
            if (info == 0) info = k + 1;
            continue;
        }

        // 3) swap rows k and p over all columns
        if (p != k)
            for (int j = 0; j < n; ++j) std::swap(at(a, lda, k, j), at(a, lda, p, j));

        // 4) compute the multipliers (column k of L)
        const double pivot = at(a, lda, k, k);
        for (int i = k + 1; i < m; ++i) at(a, lda, i, k) /= pivot;

        // 5) update the trailing sub-matrix
        for (int j = k + 1; j < n; ++j) {
            const double akj = at(a, lda, k, j);
            if (akj == 0.0) continue;
            for (int i = k + 1; i < m; ++i) at(a, lda, i, j) -= at(a, lda, i, k) * akj;
        }
    }
    return info;
}

// Solve A x = b for one right-hand side, using the factors from lu_factor.
void lu_solve(int n, const double *a, int lda, const int *ipiv, double *b)
{
    auto A = [&](int i, int j) { return a[i + static_cast<long>(j) * lda]; };
    for (int k = 0; k < n; ++k) {  // apply the row swaps in order
        const int p = ipiv[k] - 1;
        if (p != k) std::swap(b[k], b[p]);
    }
    for (int i = 0; i < n; ++i)  // forward substitution, L has unit diagonal
        for (int j = 0; j < i; ++j) b[i] -= A(i, j) * b[j];
    for (int i = n - 1; i >= 0; --i) {  // back substitution with U
        for (int j = i + 1; j < n; ++j) b[i] -= A(i, j) * b[j];
        b[i] /= A(i, i);
    }
}

int getrf(int *M, int *N, double *A, int *LDA, int *ipiv, int *info)
{
    *info = lu_factor(*M, *N, A, *LDA, ipiv);
    return 0;
}

int getri(int *N, double *A, int *LDA, int *ipiv, double * /*work*/, int *lwork, int *info)
{
    const int n = *N, lda = *LDA;
    *info = 0;
    if (*lwork == -1) return 0;  // workspace query: nothing needed
    for (int i = 0; i < n; ++i)
        if (at(A, lda, i, i) == 0.0) {
            *info = i + 1;
            return 0;
        }
    // Solve A X = I column by column with the stored LU factors.
    std::vector<double> inv(static_cast<size_t>(n) * n, 0.0);
    for (int j = 0; j < n; ++j) {
        double *col = &inv[static_cast<size_t>(j) * n];
        col[j] = 1.0;
        lu_solve(n, A, lda, ipiv, col);
    }
    for (int j = 0; j < n; ++j)
        for (int i = 0; i < n; ++i) at(A, lda, i, j) = inv[static_cast<size_t>(j) * n + i];
    return 0;
}

int gesv(int *N, int *NRHS, double *A, int *LDA, int *ipiv, double *B, int *LDB, int *info)
{
    *info = lu_factor(*N, *N, A, *LDA, ipiv);
    if (*info != 0) return 0;
    for (int r = 0; r < *NRHS; ++r) lu_solve(*N, A, *LDA, ipiv, B + static_cast<long>(r) * *LDB);
    return 0;
}

} // namespace

#ifdef _WIN32
// OpenSees' Matrix.cpp uses upper-case names on Windows.
extern "C" int DGETRF(int *M, int *N, double *A, int *LDA, int *ipiv, int *info) { return getrf(M, N, A, LDA, ipiv, info); }
extern "C" int DGETRI(int *N, double *A, int *LDA, int *ipiv, double *w, int *lw, int *info) { return getri(N, A, LDA, ipiv, w, lw, info); }
extern "C" int DGESV(int *N, int *NRHS, double *A, int *LDA, int *ipiv, double *B, int *LDB, int *info) { return gesv(N, NRHS, A, LDA, ipiv, B, LDB, info); }
#else
extern "C" int dgetrf_(int *M, int *N, double *A, int *LDA, int *ipiv, int *info) { return getrf(M, N, A, LDA, ipiv, info); }
extern "C" int dgetri_(int *N, double *A, int *LDA, int *ipiv, double *w, int *lw, int *info) { return getri(N, A, LDA, ipiv, w, lw, info); }
extern "C" int dgesv_(int *N, int *NRHS, double *A, int *LDA, int *ipiv, double *B, int *LDB, int *info) { return gesv(N, NRHS, A, LDA, ipiv, B, LDB, info); }
#endif
