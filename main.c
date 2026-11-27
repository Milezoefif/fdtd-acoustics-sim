#include <stdlib.h>
#include <stdio.h>
#include <math.h>

#define LX 2.0
#define LY 2.0
#define SPEED_OF_SOUND_IN_AIR 343.0
#define MAX_FREQUENCY 3000
#define SIMULATION_LENGTH 1

typedef struct {
    double x;
    double y;
    unsigned int i;
    unsigned int j;
} point;

typedef struct {
    point top_left;
    point bottom_right;
} obstacle;

typedef struct {
    unsigned int i;
    unsigned int j;
    double pressure;
    double velocity_x;
    double velocity_y;
} cell;

int main(void)
{
    double spatial_step_size = SPEED_OF_SOUND_IN_AIR / MAX_FREQUENCY / 10;
    int Nx = LX / spatial_step_size;
    int Ny = LY / spatial_step_size;

    float sim_time = SIMULATION_LENGTH;
    double time_step_size = spatial_step_size / (SPEED_OF_SOUND_IN_AIR * sqrt(2));
    int Nt = sim_time / time_step_size;

    cell* domain = malloc(Nx * Ny * sizeof(cell));

    // Create obstacles
    point tl;
    tl.i = 10;
    tl.j = 10;

    point br;
    br.i = 40;
    br.j = 40;

    obstacle ob1 = {tl, br};

}