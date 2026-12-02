#ifndef SIM_H
#define SIM_H

#define LX 32.0
#define LY 22.0
#define SPEED_OF_SOUND_IN_AIR 343.0
#define MAX_FREQUENCY 3000.0
#define SIMULATION_LENGTH 5.0
#define AIR_DENSITY 1.225
// safety factor to ensure Courant-Friedrichs-Lewy condition in case of floating point rounding
#define CFL_SAFETY 0.95
#define P_REF 1.0

#define START_FREQUENCY 20
#define END_FREQUENCY 3000
#define FREQUENCY_LENGTH 2.5

//#define GEN_COLORMAP
#define NUM_THREADS 8

typedef struct {
    double x;
    double y;
    int i;
    int j;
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
double clamp(double val, double low, double high);

#endif
