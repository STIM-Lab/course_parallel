#include <iostream>
#include <iomanip>
#include <omp.h>

#define SAMPLES 1000000000
#define THREADS 20

double calc_serial(unsigned long N) {
    double step = 1.0 / N;
    double sum = 0.0;
    for (unsigned long i = 0; i < N; i++) {
        double x = (i + 0.5) * step;
        sum += 4.0 / (1.0 + x * x);
    }
    return step * sum;
}

double calc_roundrobin(unsigned long N, int T) {

    double step = 1.0/N;

    double* sum = new double[T];
    omp_set_num_threads(T);
    int actual_threads = 0;

#pragma omp parallel
    {
        int id = omp_get_thread_num();
        int nt = omp_get_num_threads();
        if (id == 0) actual_threads = nt;
        sum[id] = 0.0;
        for (unsigned long i = id; i < N; i += nt) {
            double x = (i + 0.5) * step;
            sum[id] += 4.0 / (1.0 + x * x);
        }
    }

    double pi = 0.0;
    for (int ti = 0; ti < actual_threads; ti++)
        pi += sum[ti] * step;
    return pi;
}


double calc_synchronized(unsigned long N, int T) {
    double pi = 0.0;
    double step = 1.0 / N;
    omp_set_num_threads(T);

    #pragma omp parallel
    {
        int id = omp_get_thread_num();
        int nt = omp_get_num_threads();
        double sum = 0.0;
        for (unsigned long i=id; i < N; i+=nt) {
            double x = (i + 0.5) * step;
            sum += 4.0 / (1.0 + x * x);
        }

        #pragma omp critical
        {
            pi += sum * step;
        }
    }
    return pi;
}

double calc_parfor(unsigned long N) {
    double step = 1.0 / N;
    double sum = 0.0;
    #pragma omp parallel
    {
        #pragma omp for
        for (unsigned long i = 0; i < N; i++) {
            double x = (i + 0.5) * step;
            sum += 4.0 / (1.0 + x * x);
        }
    }
    return step * sum;
}

int main() {
    double epsilon = 0.0001;

    int spacing = 20;
    std::cout<<std::setw(spacing)<<" threads:";
    std::cout<<std::setw(spacing)<<"(serial)";
    std::cout<<std::setw(spacing)<<"(rr)";
    std::cout<<std::setw(spacing)<<"(sync)";
    std::cout<<std::endl;

    for (int ti = 1; ti <= THREADS; ti++) {

        double t_serial_start = omp_get_wtime();
        double pi_serial = calc_serial(SAMPLES);
        double t_serial = (omp_get_wtime() - t_serial_start)*1000;


        double t_rr_start = omp_get_wtime();
        double pi_rr = calc_roundrobin(SAMPLES, ti);
        double t_rr = (omp_get_wtime() - t_rr_start) * 1000;
        if (std::abs(pi_rr - pi_serial) > epsilon) throw std::runtime_error("incorrect result in round robin code");



        double t_sync_start = omp_get_wtime();
        double pi_sync = calc_synchronized(SAMPLES, ti);
        double t_sync = (omp_get_wtime() - t_sync_start) * 1000;
        if (std::abs(pi_sync - pi_serial) > epsilon) throw std::runtime_error("incorrect result in synchronized code");


        int spacing = 20;
        std::cout<<std::setw(spacing)<<ti;
        std::cout<<std::setw(spacing)<<t_serial;
        std::cout<<std::setw(spacing)<<t_rr;
        std::cout<<std::setw(spacing)<<t_sync;
        std::cout<<std::endl;
    }


}