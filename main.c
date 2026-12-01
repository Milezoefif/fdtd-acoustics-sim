#include <stdlib.h>
#include <stdio.h>
#include <math.h>

// ffmpeg -r 60 -i output-img%03d.ppm -c:v libx264 -crf 0 output.mp4

#define LX 2.0
#define LY 2.0
#define SPEED_OF_SOUND_IN_AIR 343.0
#define MAX_FREQUENCY 3000.0
#define SIMULATION_LENGTH 3.0
#define AIR_DENSITY 1.225
// safety factor to ensure Courant-Friedrichs-Lewy condition in case of floating point rounding
#define CFL_SAFETY 0.95

#define START_FREQUENCY 20
#define END_FREQUENCY 3000
#define FREQUENCY_LENGTH 1.5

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

    double sim_time = SIMULATION_LENGTH;
    double time_step_size = CFL_SAFETY * spatial_step_size / (SPEED_OF_SOUND_IN_AIR * sqrt(2));
    int Nt = sim_time / time_step_size;

    domain dom;
    dom.grid = malloc(Nx * Ny * sizeof(cell));
    dom.width = Nx;
    dom.height = Ny;

    // Create obstacles
    point tl;
    tl.i = 40;
    tl.j = 20;

    point br;
    br.i = 60;
    br.j = 160;

    obstacle ob1 = {tl, br};

    point source;
    source.i = Nx / 2;
    source.j = Ny / 2;
    
    for (int j = 0; j < Ny; j++) {
        for (int i = 0; i < Nx; i++) {
            cell* c = get_cell(dom, i, j);
            c->pressure = 0.0;
            c->velocity_x = 0.0;
            c->velocity_y = 0.0;
       }
    }

    FILE* p_file = fopen("pressures.txt", "w");
    FILE* img_file;
    char buf[256];
    int img_num = 0;

    double max_pressure = 0;

    for (int t = 0; t <= Nt; t++) {

        // Velocity field updates
        for (int j = 0; j < Ny; j++) {
            for (int i = 0; i < Nx - 1; i++) {
                cell* c = get_cell(dom, i, j);
                cell* east_cell = get_cell(dom, i + 1, j);

                double courant = time_step_size / (AIR_DENSITY * spatial_step_size);
                c->velocity_x -= courant * (east_cell->pressure - c->pressure);
           }
        }

       for (int j = 0; j < Ny - 1; j++) {
            for (int i = 0; i < Nx; i++) {
                cell* c = get_cell(dom, i, j);
                cell* north_cell = get_cell(dom, i, j + 1);

                double courant = time_step_size / (AIR_DENSITY * spatial_step_size);
                c->velocity_y -= courant * (north_cell->pressure - c->pressure);
           }
        }

        // Source injection
        int source_width = fmax(2, (int)((SPEED_OF_SOUND_IN_AIR / MAX_FREQUENCY) / (2 * spatial_step_size)));

        double f1 = START_FREQUENCY;
        double f2 = END_FREQUENCY;
        double T = FREQUENCY_LENGTH;

        double time = t * time_step_size;
        double pt = sin((2 * M_PI * f1 * T) / log(f2 / f1) * (exp((time / T) * log(f2 / f1)) - 1));

        for (int j = source.j; j < source.j + source_width; j++) {
            for (int i = source.i; i < source.i + source_width; i++) {
                cell* c = get_cell(dom, i, j);
                c->pressure += pt; 
            }
        }

        // Reflections from obstacles
        for (int j = ob1.top_left.j; j <= ob1.bottom_right.j; j++) {
            for (int i = ob1.top_left.i; i <= ob1.bottom_right.i; i++) {
                cell* c = get_cell(dom, i, j);
                c->velocity_x = 0;
                c->velocity_y = 0;
            }
        }
       
        // Closed room walls
        for (int i = 0; i < Nx; i++) {
            cell* c1 = get_cell(dom, i, 0);
            cell* c2 = get_cell(dom, i, Ny - 1);
            c1->velocity_x = 0; 
            c1->velocity_y = 0; 
            c2->velocity_x = 0;
            c2->velocity_y = 0;
        }
        for (int j = 0; j < Ny; j++) {
            cell* c1 = get_cell(dom, 0, j);
            cell* c2 = get_cell(dom, Nx - 1, j);
            c1->velocity_x = 0; 
            c1->velocity_y = 0; 
            c2->velocity_x = 0;
            c2->velocity_y = 0;
        }
        
        // Pressure field updates
        for (int j = 0; j < Ny; j++) {
            for (int i = 0; i < Nx; i++) {
                cell* c = get_cell(dom, i, j);

                double west_velocity_x = 0;
                if (i > 0)
                    west_velocity_x = get_cell(dom, i - 1, j)->velocity_x;

                double south_velocity_y = 0;
                if (j > 0)
                    south_velocity_y = get_cell(dom, i, j - 1)->velocity_y;

                double dp_x = c->velocity_x - west_velocity_x;
                double dp_y = c->velocity_y - south_velocity_y;
                if (i == 0 || j == 0)
                    printf("%lf\n", AIR_DENSITY * pow(SPEED_OF_SOUND_IN_AIR, 2) * time_step_size * ((dp_x + dp_y) / spatial_step_size));
                c->pressure -= AIR_DENSITY * pow(SPEED_OF_SOUND_IN_AIR, 2) * time_step_size * ((dp_x + dp_y) / spatial_step_size);
                max_pressure = fmax(max_pressure, fabs(c->pressure));
            }
        }

        int frame_interval = Nt / (sim_time * 60);
        if (t % frame_interval == 0 || t == 0 || t == Nt - 1) {
            snprintf(buf, sizeof(buf), "./images/output-img%03d.ppm", img_num++);
            const char* output_path = buf;
            img_file = fopen(output_path, "wb");
            fprintf(img_file, "P6\n");
            fprintf(img_file, "%d %d\n", Nx, Ny);
            fprintf(img_file, "255\n");
            for (int j = 0; j < Ny; j++) {
                for (int i = 0; i < Nx; i++) {
                    cell* c = get_cell(dom, i, j);
                    double normalized = fabs(c->pressure) / max_pressure;
                    char red;
                    char green;
                    char blue;
                    if (normalized < 0.5) {
                        green = 255 * normalized * 2;
                        blue = 255 - green;
                        red = 0;
                    } else {
                        red = (normalized * 2 - 1) * 255;
                        green = 255 - red;
                        blue = 0;
                    }
                    fputc(red, img_file);
                    fputc(green, img_file);
                    fputc(blue, img_file);
                }
            }
            fclose(img_file);
        }

        fprintf(p_file, "%lf\n%lf\n", time, get_cell(dom, 50, 50)->pressure);
    }

    fclose(p_file);
    printf("%lf\n", max_pressure);

    system("rm output.mp4");
    system("ffmpeg -r 60 -i ./images/output-img%03d.ppm -c:v libx264 -crf 0 output.mp4");
}

cell* get_cell(domain dom, int i, int j) {
    if (i >= dom.width || j >= dom.height) {
        printf("Error: attempted to get cell from out of grid bounds\n");
        exit(1);
    }
    return &dom.grid[i + j * dom.width];
}