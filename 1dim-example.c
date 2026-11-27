#include <stdio.h>
#include <math.h>

#define SIZE 200

int main(void)
{
    double ez[SIZE] = {0.};
    double hy[SIZE] = {0.};
    double imp0 = 377.0;

    int max_time = 250;

    for (int t = 0; t < max_time; t++) {

        for (int i = 0; i < SIZE - 1; i++)
            hy[i] = hy[i] + (ez[i + 1] - ez[i]) / imp0;

        for (int i = 1; i < SIZE; i++)
            ez[i] = ez[i] + (hy[i] - hy[i - 1]) * imp0;

        ez[0] = exp(-(t - 30.) * (t - 30.) / 100.);

        printf("%g\n", ez[50]);
    }

    return 0;
}