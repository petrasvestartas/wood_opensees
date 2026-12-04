// Checks the built-in LU routines (src/opensees_glue/lapack_fallback.cpp)
// against systems whose answers are known exactly, including one that needs
// row pivoting and one that is singular.

#include <cmath>
#include <cstdio>
#include <vector>

#ifdef _WIN32
extern "C" int DGETRF(int *, int *, double *, int *, int *, int *);
extern "C" int DGETRI(int *, double *, int *, int *, double *, int *, int *);
extern "C" int DGESV(int *, int *, double *, int *, int *, double *, int *, int *);
#define dgetrf_ DGETRF
#define dgetri_ DGETRI
#define dgesv_ DGESV
#else
extern "C" int dgetrf_(int *, int *, double *, int *, int *, int *);
extern "C" int dgetri_(int *, double *, int *, int *, double *, int *, int *);
extern "C" int dgesv_(int *, int *, double *, int *, int *, double *, int *, int *);
#endif

static int failures = 0;
static void expect(bool ok, const char *what)
{
    std::printf("  %-55s %s\n", what, ok ? "ok" : "FAILED");
    if (!ok) ++failures;
}

int main()
{
    // 1) Solve A x = b. Column-major storage. A has a 0 in the top-left corner,
    //    so it cannot be solved without swapping rows.
    //    A = [0 2 1; 1 1 1; 2 1 3], x = [1 2 3]  ->  b = A x = [7 6 13]
    {
        int n = 3, nrhs = 1, lda = 3, ldb = 3, info = -1;
        std::vector<double> A = {0, 1, 2, 2, 1, 1, 1, 1, 3};
        std::vector<double> b = {7, 6, 13};
        int ipiv[3];
        dgesv_(&n, &nrhs, A.data(), &lda, ipiv, b.data(), &ldb, &info);
        expect(info == 0, "dgesv: info == 0 on a matrix needing pivoting");
        expect(std::fabs(b[0] - 1) < 1e-14 && std::fabs(b[1] - 2) < 1e-14 && std::fabs(b[2] - 3) < 1e-14,
               "dgesv: x = [1 2 3]");
    }

    // 2) Inverse of a beam-like stiffness matrix K = [4 2; 2 4] (EI/L = 1).
    //    K^-1 = 1/12 [4 -2; -2 4]
    {
        int n = 2, lda = 2, info = -1, lwork = 4;
        std::vector<double> K = {4, 2, 2, 4}, work(4);
        int ipiv[2];
        dgetrf_(&n, &n, K.data(), &lda, ipiv, &info);
        expect(info == 0, "dgetrf: info == 0");
        dgetri_(&n, K.data(), &lda, ipiv, work.data(), &lwork, &info);
        expect(info == 0, "dgetri: info == 0");
        const double e[4] = {4.0 / 12, -2.0 / 12, -2.0 / 12, 4.0 / 12};
        double err = 0;
        for (int i = 0; i < 4; ++i) err = std::fmax(err, std::fabs(K[i] - e[i]));
        expect(err < 1e-15, "dgetri: K^-1 = 1/12 [4 -2; -2 4]");
    }

    // 3) A random-ish 6x6 matrix: A * inv(A) must be the identity.
    {
        int n = 6, lda = 6, info = -1, lwork = 36;
        std::vector<double> A(36), Ainv(36), work(36);
        for (int j = 0; j < 6; ++j)
            for (int i = 0; i < 6; ++i) A[i + 6 * j] = std::sin(1.0 + i * 7 + j * 3) + (i == j ? 3.0 : 0.0);
        Ainv = A;
        int ipiv[6];
        dgetrf_(&n, &n, Ainv.data(), &lda, ipiv, &info);
        dgetri_(&n, Ainv.data(), &lda, ipiv, work.data(), &lwork, &info);
        double err = 0;
        for (int i = 0; i < 6; ++i)
            for (int j = 0; j < 6; ++j) {
                double s = 0;
                for (int k = 0; k < 6; ++k) s += A[i + 6 * k] * Ainv[k + 6 * j];
                err = std::fmax(err, std::fabs(s - (i == j ? 1.0 : 0.0)));
            }
        expect(info == 0 && err < 1e-13, "6x6: A * inv(A) = I");
    }

    // 4) A singular matrix must be reported through info > 0.
    {
        int n = 2, nrhs = 1, lda = 2, ldb = 2, info = 0;
        std::vector<double> A = {1, 2, 2, 4}, b = {1, 1};
        int ipiv[2];
        dgesv_(&n, &nrhs, A.data(), &lda, ipiv, b.data(), &ldb, &info);
        expect(info == 2, "dgesv: singular matrix reported (info == 2)");
    }

    std::printf("%s\n", failures == 0 ? "all LAPACK fallback checks passed" : "LAPACK fallback checks FAILED");
    return failures == 0 ? 0 : 1;
}
