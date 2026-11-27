#include <stdio.h>

#define LX 10.0
#define LY 10.0
#define SPEED_OF_SOUND_IN_AIR 343.0
#define MAX_FREQUENCY 3000

int main(void)
{
    double spatial_step_size = (SPEED_OF_SOUND_IN_AIR / MAX_FREQUENCY) / 10;
    int Nx = LX / spatial_step_size;
    int Ny = LY / spatial_step_size;
    printf("%d %d\n", Nx, Ny);
}