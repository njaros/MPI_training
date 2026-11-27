#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

double fn1(double x) {
    return (exp(x) / (exp(x) + exp(-x)));
}

double fn2(double x) {
    return (x * x);
}

double fn3(double x) {
    return (1);
}

double fn4(double x) {
    return 3 * x * x * x - 2 * x * x + 5 * x + 1;
}

double fn5(double x) {
    return 1 / (1 + exp(-x));
}

double integral(double (*fn)(double), double start, double end, double precision) {
    int rank;
    int world_size;
    double res = 0;
    double *collector;
    double width;
    double job_range;

    if (start > end) {
        printf("start cannot be higher than end\n");
        exit(1);
    }
    if (precision < 0) {
        printf("precision must be positive\n");
        exit(1);
    }

    MPI_Comm_size(MPI_COMM_WORLD, &world_size);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);

    job_range = (end - start) / (double)world_size;
    start += rank * job_range;
    end = start + job_range;
    while (start < end) {
        width = fmin(precision, end - start);
        res += width * fabs(fn(start));
        start += precision;
    }

    if (rank == 0) {
        collector = malloc(sizeof(double) * world_size);
        if (collector == NULL) {
            printf("malloc error\n");
            exit(1);
        }
    }

    MPI_Gather(&res, 1, MPI_DOUBLE, collector, 1, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    
    if (rank == 0) {
        res = 0;
        for (int i = 0; i < world_size; i++) {
            res += collector[i];
        }
        free(collector);
    }

    return res;
}

int main() {
    int rank;
    double res;
    double (*fn[5])(double) = {fn1, fn2, fn3, fn4, fn5};
    double starts[5] = {0, -10, -10, -20, -1};
    double ends[5] = {3, 10, 10, 8, 1};
    double precisions[5] = {0.0003, 0.001, 0.001, 0.001, 0.00001};
    const char *fn_desc[5] = {"(e(x) / (e(x) + e(-x)))", "x²", "1", "3x^3 - 2x² + 5x + 1", "sigmoid(x)"};

    MPI_Init(NULL, NULL);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    for (int i = 0; i < 5; i++) {
        res = integral(fn[i], starts[i], ends[i], precisions[i]);
        if (rank == 0) {
            printf("integral from %f to %f with precision %e of f = %s = %f\n", starts[i], ends[i], precisions[i], fn_desc[i], res);
        }
    }
    MPI_Finalize();
}