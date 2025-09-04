
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

static void print_matrix(const char *name, int **M, int rows, int cols) {
    printf("%s:\n", name);
    for (int i = 0; i < rows; ++i) {
        printf("  P%-2d |", i);
        for (int j = 0; j < cols; ++j) {
            printf(" %d", M[i][j]);
        }
        printf("\n");
    }
}

static void print_vector(const char *name, int *V, int n) {
    printf("%s: [", name);
    for (int i = 0; i < n; ++i) {
        printf("%d%s", V[i], (i + 1 == n) ? "" : " ");
    }
    printf("]\n");
}

int main(void) {
    int P, R;

    printf("Number of processes P: ");
    if (scanf("%d", &P) != 1 || P <= 0) {
        fprintf(stderr, "Invalid P.\n");
        return 1;
    }
    printf("Number of resource types R: ");
    if (scanf("%d", &R) != 1 || R <= 0) {
        fprintf(stderr, "Invalid R.\n");
        return 1;
    }

    // Allocate 2D matrices
    int **Allocation = (int **)malloc(P * sizeof(int *));
    int **Max        = (int **)malloc(P * sizeof(int *));
    int **Need       = (int **)malloc(P * sizeof(int *));
    if (!Allocation || !Max || !Need) {
        fprintf(stderr, "Memory allocation failed.\n");
        return 1;
    }
    for (int i = 0; i < P; ++i) {
        Allocation[i] = (int *)calloc(R, sizeof(int));
        Max[i]        = (int *)calloc(R, sizeof(int));
        Need[i]       = (int *)calloc(R, sizeof(int));
        if (!Allocation[i] || !Max[i] || !Need[i]) {
            fprintf(stderr, "Memory allocation failed.\n");
            return 1;
        }
    }

    int *Available = (int *)calloc(R, sizeof(int));
    int *Work      = (int *)calloc(R, sizeof(int));
    bool *Finish   = (bool *)calloc(P, sizeof(bool));
    int *safeSeq   = (int *)malloc(P * sizeof(int));

    if (!Available || !Work || !Finish || !safeSeq) {
        fprintf(stderr, "Memory allocation failed.\n");
        return 1;
    }

    // Read Allocation
    printf("\nEnter Allocation matrix A[P][R] (row-wise for P0..P%d):\n", P-1);
    for (int i = 0; i < P; ++i) {
        for (int j = 0; j < R; ++j) {
            if (scanf("%d", &Allocation[i][j]) != 1 || Allocation[i][j] < 0) {
                fprintf(stderr, "Invalid Allocation at (%d,%d)\n", i, j);
                return 1;
            }
        }
    }

    // Read Max
    printf("\nEnter Max matrix M[P][R] (row-wise for P0..P%d):\n", P-1);
    for (int i = 0; i < P; ++i) {
        for (int j = 0; j < R; ++j) {
            if (scanf("%d", &Max[i][j]) != 1 || Max[i][j] < 0) {
                fprintf(stderr, "Invalid Max at (%d,%d)\n", i, j);
                return 1;
            }
            if (Max[i][j] < Allocation[i][j]) {
                fprintf(stderr, "Invalid input: Max[%d][%d] < Allocation[%d][%d]\n",
                        i, j, i, j);
                return 1;
            }
        }
    }

    // Read Available
    printf("\nEnter Available vector V[R]:\n");
    for (int j = 0; j < R; ++j) {
        if (scanf("%d", &Available[j]) != 1 || Available[j] < 0) {
            fprintf(stderr, "Invalid Available at (%d)\n", j);
            return 1;
        }
        Work[j] = Available[j]; // initialize Work = Available
    }

    // Compute Need = Max - Allocation
    for (int i = 0; i < P; ++i) {
        for (int j = 0; j < R; ++j) {
            Need[i][j] = Max[i][j] - Allocation[i][j];
        }
    }

    printf("\n===== Input State =====\n");
    print_matrix("Allocation", Allocation, P, R);
    print_matrix("Max       ", Max,        P, R);
    print_matrix("Need      ", Need,       P, R);
    print_vector("Available ", Available, R);

    // Safety Algorithm
    printf("\n===== Safety Check (Banker's Algorithm) =====\n");
    int count = 0;
    int iter = 0;

    while (count < P) {
        bool progressed = false;
        printf("\n-- Iteration %d --\n", ++iter);
        print_vector("Work before iteration", Work, R);

        for (int i = 0; i < P; ++i) {
            if (Finish[i]) continue;

            bool canRun = true;
            for (int j = 0; j < R; ++j) {
                if (Need[i][j] > Work[j]) { // Need must be <= Work
                    canRun = false;
                    break;
                }
            }

            if (canRun) {
                // "Execute" process i: release its Allocation to Work
                printf("Process P%d can run (Need <= Work). ", i);
                printf("Releasing Allocation back to Work: [");
                for (int j = 0; j < R; ++j) {
                    printf("%d%s", Allocation[i][j], (j+1==R)?"": " ");
                }
                printf("]\n");

                for (int j = 0; j < R; ++j) {
                    Work[j] += Allocation[i][j];
                }
                Finish[i] = true;
                safeSeq[count++] = i;
                progressed = true;

                print_vector("Work after releasing", Work, R);
            }
        }

        if (!progressed) {
            // No process could proceed in this pass => unsafe
            printf("\nNo further progress possible. System is UNSAFE (deadlock possible).\n");
            printf("Unfinished processes and their Needs vs current Work:\n");
            for (int i = 0; i < P; ++i) {
                if (!Finish[i]) {
                    printf("  P%d Need: [", i);
                    for (int j = 0; j < R; ++j) {
                        printf("%d%s", Need[i][j], (j+1==R)?"": " ");
                    }
                    printf("]  (Work: [");
                    for (int j = 0; j < R; ++j) {
                        printf("%d%s", Work[j], (j+1==R)?"": " ");
                    }
                    printf("])\n");
                }
            }
            // Clean up and exit with failure code 2 to signal unsafe state
            for (int i = 0; i < P; ++i) { free(Allocation[i]); free(Max[i]); free(Need[i]); }
            free(Allocation); free(Max); free(Need);
            free(Available); free(Work); free(Finish); free(safeSeq);
            return 2;
        }
    }

    // If we reach here, Finish[i] == true for all i
    printf("\nSystem is SAFE.\nSafe sequence: <");
    for (int i = 0; i < P; ++i) {
        printf("P%d%s", safeSeq[i], (i+1==P) ? "" : ", ");
    }
    printf(">\n");

    
    for (int i = 0; i < P; ++i) { free(Allocation[i]); free(Max[i]); free(Need[i]); }
    free(Allocation); free(Max); free(Need);
    free(Available); free(Work); free(Finish); free(safeSeq);

    return 0;
}
