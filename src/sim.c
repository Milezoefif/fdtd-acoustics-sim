#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#ifdef _OPENMP
#   include <omp.h>
#endif

#include "turbo.h"
#include "sim.h"

#ifndef M_PI
#	define M_PI 3.1415926535897932384626433832
#endif

int main(int argc, char** argv)
{
    if (argc != 4) {
        printf("Error: usage looks like 'sim [num threads] [domain width] [domain height]'\n");
        exit(1);
    }
    int num_threads = strtol(argv[1], NULL, 10);
    omp_set_num_threads(num_threads);

    double domain_width = strtod(argv[2], NULL); 
    double domain_height = strtod(argv[3], NULL); 

    double spatial_step_size = SPEED_OF_SOUND_IN_AIR / MAX_FREQUENCY / 10;
    int Nx = domain_width / spatial_step_size;
    int Ny = domain_height / spatial_step_size;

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
   
#   pragma omp parallel for collapse(2)
    for (int j = 0; j < Ny; j++) {
        for (int i = 0; i < Nx; i++) {
            cell* c = get_cell(dom, i, j);
            c->pressure = 0.0;
            c->velocity_x = 0.0;
            c->velocity_y = 0.0;
       }
    }

#   ifdef GEN_COLORMAP

    FILE* p_file = fopen("pressures.txt", "w");
    FILE* img_file;
    char buf[256];
    int img_num = 0;

#   endif

    int source_width = fmax(2, (int)((SPEED_OF_SOUND_IN_AIR / MAX_FREQUENCY) / (2 * spatial_step_size)));

    double f1 = START_FREQUENCY;
    double f2 = END_FREQUENCY;
    double T = FREQUENCY_LENGTH;

    double start_time = omp_get_wtime();

    for (int t = 0; t <= Nt; t++) {

        // Velocity field updates
#       pragma omp parallel for collapse(2)
        for (int j = 0; j < Ny; j++) {
            for (int i = 0; i < Nx; i++) {
                cell* c = get_cell(dom, i, j);
                double courant = time_step_size / (AIR_DENSITY * spatial_step_size);

                if (j < Ny - 1) {
                    cell* north_cell = get_cell(dom, i, j + 1);
                    c->velocity_y -= courant * (north_cell->pressure - c->pressure);
                }

                if (i < Nx - 1) {
                    cell* east_cell = get_cell(dom, i + 1, j);
                    c->velocity_x -= courant * (east_cell->pressure - c->pressure);
                }
            }
        }

        // Source injection
        double time = t * time_step_size;

        if (time <= T) {
            double pt = sin((2 * M_PI * f1 * T) / log(f2 / f1) * (exp((time / T) * log(f2 / f1)) - 1));

            for (int j = source.j; j < source.j + source_width; j++) {
                for (int i = source.i; i < source.i + source_width; i++) {
                    cell* c = get_cell(dom, i, j);
                    c->pressure += pt / pow(source_width, 2); 
                }
            }
        }

        // Reflections from obstacles
#       pragma omp parallel for collapse(2)
        for (int j = ob1.top_left.j; j <= ob1.bottom_right.j; j++) {
            for (int i = ob1.top_left.i; i <= ob1.bottom_right.i; i++) {
                cell* c = get_cell(dom, i, j);
                c->velocity_x = 0;
                c->velocity_y = 0;
            }
        }
       
        // Closed room walls
#       pragma omp parallel for
        for (int i = 0; i < Nx; i++) {
            cell* c1 = get_cell(dom, i, 0);
            cell* c2 = get_cell(dom, i, Ny - 1);
            c1->velocity_x = 0; 
            c1->velocity_y = 0; 
            c2->velocity_x = 0;
            c2->velocity_y = 0;
        }

#       pragma omp parallel for
        for (int j = 0; j < Ny; j++) {
            cell* c1 = get_cell(dom, 0, j);
            cell* c2 = get_cell(dom, Nx - 1, j);
            c1->velocity_x = 0; 
            c1->velocity_y = 0; 
            c2->velocity_x = 0;
            c2->velocity_y = 0;
        }
        
        // Pressure field updates
#       pragma omp parallel for collapse(2)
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
                c->pressure -= AIR_DENSITY * pow(SPEED_OF_SOUND_IN_AIR, 2) * time_step_size * ((dp_x + dp_y) / spatial_step_size);
            }
        }

#       ifdef GEN_COLORMAP

        int frame_interval = Nt / (sim_time * 60);
        if (t % frame_interval == 0 || t == 0 || t == Nt - 1) {
            snprintf(buf, sizeof(buf), "./images/output-img%03d.ppm", img_num++);
            const char* output_path = buf;
            img_file = fopen(output_path, "wb");
            fprintf(img_file, "P6\n%d %d\n255\n", Nx, Ny);
            for (int j = 0; j < Ny; j++) {
                for (int i = 0; i < Nx; i++) {
                    cell* c = get_cell(dom, i, j);
                    double normalized = clamp(fabs(c->pressure) / P_REF, 0.0, 1.0);
                    unsigned char* rgb = turbo_srgb_bytes[(int)(normalized * 255)];

                    fputc(rgb[0], img_file);
                    fputc(rgb[1], img_file);
                    fputc(rgb[2], img_file);
                }
            }
            fclose(img_file);
        }

        fprintf(p_file, "%lf\n%lf\n", time, get_cell(dom, 100, 100)->pressure);

#       endif
    }

    double end_time = omp_get_wtime();

#   ifdef GEN_COLORMAP

    fclose(p_file);

    system("rm output.mp4");
    system("ffmpeg -r 60 -i ./images/output-img%03d.ppm -c:v libx264 -crf 0 output.mp4");

#   endif

    printf("threads=%d, time=%lf\n", num_threads, end_time - start_time);

    return 0;
}

cell* get_cell(domain dom, int i, int j)
{
    if (i >= dom.width || j >= dom.height) {
        printf("Error: attempted to get cell from out of grid bounds\n");
        exit(1);
    }
    return &dom.grid[i + j * dom.width];
}

double clamp(double val, double low, double high)
{
    if (val < low)
        return low;
    if (val > high)
        return high;
    return val;
}
