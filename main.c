#include <stdlib.h>
#include <stdio.h>
#include <math.h>

#define LX 2.0
#define LY 2.0
#define SPEED_OF_SOUND_IN_AIR 343.0
#define MAX_FREQUENCY 3000
#define SIMULATION_LENGTH 1
#define AIR_DENSITY 1.225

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
    double pressure;
    double velocity_x;
    double velocity_y;
} cell;

typedef struct {
    cell* grid;
    int width;
    int height; 
} domain;

cell* get_cell(domain dom, int i, int j);

int main(void)
{
    double spatial_step_size = SPEED_OF_SOUND_IN_AIR / MAX_FREQUENCY / 10;
    int Nx = LX / spatial_step_size;
    int Ny = LY / spatial_step_size;

    float sim_time = SIMULATION_LENGTH;
    double time_step_size = spatial_step_size / (SPEED_OF_SOUND_IN_AIR * sqrt(2));
    int Nt = sim_time / time_step_size;

    domain dom;
    dom.grid = malloc(Nx * Ny * sizeof(cell));
    dom.width = Nx;
    dom.height = Ny;

    // Create obstacles
    point tl;
    tl.i = 10;
    tl.j = 10;

    point br;
    br.i = 40;
    br.j = 40;

    obstacle ob1 = {tl, br};
    
    for (int j = 0; j < Ny; j++) {
        for (int i = 0; i < Nx; i++) {
            cell* c = get_cell(dom, i, j);
            c->pressure = 0.0;
            c->velocity_x = 0.0;
            c->velocity_y = 0.0;
        }
    }

    for (int t = 0; t < Nt; t++) {

        for (int j = 0; j < Ny; j++) {
            for (int i = 0; i < Nx; i++) {

                cell* c = get_cell(dom, i, j);
                cell* east_cell = get_cell(dom, i + 1, j);
                cell* north_cell = get_cell(dom, i, j + 1);

                // Velocity field updates
                double courant = time_step_size / (AIR_DENSITY * spatial_step_size);
                c->velocity_x -= courant * (east_cell->pressure - c->pressure);
                c->velocity_y -= courant * (north_cell->pressure - c->pressure);

                // Source injection

                // Reflections from obstacles

                // Pressure field updates
            }
        }
    }
}

cell* get_cell(domain dom, int i, int j) {
    if (i >= dom.width || j >= dom.height) {
        printf("Error: attempted to get cell from out of grid bounds\n");
        exit(1);
    }
    return &dom.grid[i + j * dom.width];
}