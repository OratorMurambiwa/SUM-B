#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <numeric>
#include <random>
#include <string>
#include <vector>

#ifdef _OPENMP
#include <omp.h>
#endif

struct Stats {
    double sum;
    double mean;
    double minv;
    double maxv;
};

static Stats serial_stats(const std::vector<double>& data) {
    double sum = 0.0;
    double minv = std::numeric_limits<double>::infinity();
    double maxv = -std::numeric_limits<double>::infinity();

    for (size_t i = 0; i < data.size(); i++) {
        sum += data[i];
        minv = std::min(minv, data[i]);
        maxv = std::max(maxv, data[i]);
    }

    double mean = sum / static_cast<double>(data.size());
    return {sum, mean, minv, maxv};
}

static Stats omp_stats(const std::vector<double>& data) {
    double sum = 0.0;
    double minv = std::numeric_limits<double>::infinity();
    double maxv = -std::numeric_limits<double>::infinity();

    // Using reductions for min/max
    #pragma omp parallel for reduction(+:sum) reduction(min:minv) reduction(max:maxv)
    for (long long i = 0; i < static_cast<long long>(data.size()); i++) {
        sum += data[static_cast<size_t>(i)];
        minv = std::min(minv, data[static_cast<size_t>(i)]);
        maxv = std::max(maxv, data[static_cast<size_t>(i)]);
    }

    double mean = sum / static_cast<double>(data.size());
    return {sum, mean, minv, maxv};
}

template <typename Func>
static double time_ms(Func fn) {
    auto t0 = std::chrono::steady_clock::now();
    fn();
    auto t1 = std::chrono::steady_clock::now();
    std::chrono::duration<double, std::milli> ms = t1 - t0;
    return ms.count();
}

static void write_csv_row(std::ofstream& out,
                          int threads,
                          double serial_ms,
                          double parallel_ms) {
    double speedup = serial_ms / parallel_ms;
    out << threads << ","
        << std::fixed << std::setprecision(3)
        << serial_ms << ","
        << parallel_ms << ","
        << speedup << "\n";
}

int main(int argc, char** argv) {
    size_t N = 10'000'000;
    int max_threads_to_test = 8;

    if (argc >= 2) N = static_cast<size_t>(std::stoll(argv[1]));
    if (argc >= 3) max_threads_to_test = std::stoi(argv[2]);

    std::cout << "N = " << N << "\n";
    std::cout << "Max threads to test = " << max_threads_to_test << "\n";

    // Making some random data
    std::vector<double> data(N);

    std::mt19937_64 rng(12345);
    std::uniform_real_distribution<double> dist(0.0, 1.0);

    for (size_t i = 0; i < N; i++) {
        data[i] = dist(rng);
    }

    // Run serial once to warm up, cuts down on weird timing stuff
    Stats s_serial{};
    double serial_ms = time_ms([&] { s_serial = serial_stats(data); });

    std::cout << "Serial stats: sum=" << s_serial.sum
              << " mean=" << s_serial.mean
              << " min=" << s_serial.minv
              << " max=" << s_serial.maxv
              << " time(ms)=" << serial_ms << "\n";

    // Writing results to CSV
    std::string csv_path = "data/results.csv";
    std::ofstream out(csv_path);
    if (!out) {
        std::cerr << "Could not open " << csv_path << " for writing.\n";
        return 1;
    }

    out << "threads,serial_ms,parallel_ms,speedup\n";

    // Testing different thread numbers from 1 to max
    for (int threads = 1; threads <= max_threads_to_test; threads++) {
        #ifdef _OPENMP
        omp_set_num_threads(threads);
        #endif

        Stats s_par{};
        double parallel_ms = time_ms([&] { s_par = omp_stats(data); });

        // Double-checking sums match up close enough
        double diff = std::abs(s_serial.sum - s_par.sum);

        std::cout << "Threads=" << threads
                  << " Parallel time(ms)=" << parallel_ms
                  << " Speedup=" << (serial_ms / parallel_ms)
                  << " |sum diff|=" << diff
                  << "\n";

        write_csv_row(out, threads, serial_ms, parallel_ms);
    }

    std::cout << "Wrote: " << csv_path << "\n";
    std::cout << "Next: run Python plot script in plots/plot.py\n";
    return 0;
}
