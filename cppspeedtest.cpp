#include <iostream>
#include <thread>
#include <vector>
#include <atomic>
#include <chrono>
#include <conio.h>
#include <windows.h>
using namespace std::chrono;
constexpr long long CHUNK = 20000000;
void countWorker(std::atomic<bool>& stopFlag, long long& resultOut) {
    volatile long long dummy = 0; 
    long long localCount = 0;
    while (!stopFlag.load(std::memory_order_relaxed)) {
        for (long long i = 0; i < CHUNK; i++) {
            dummy++;
            localCount++;
        }
    }
    resultOut = localCount;
}
void runBenchmark(double durationSeconds) {
    bool infinite = (durationSeconds <= 0);
    unsigned int numThreads = std::thread::hardware_concurrency();
    if (numThreads == 0) numThreads = 1;
    std::atomic<bool> stopFlag(false);
    std::vector<long long> results(numThreads, 0);
    std::vector<std::thread> workers;
    auto start = high_resolution_clock::now();
    for (unsigned int i = 0; i < numThreads; i++) {
        workers.emplace_back(countWorker, std::ref(stopFlag), std::ref(results[i]));
    }
    bool stoppedByEsc = false;
    while (true) {
        if (_kbhit()) {
            int ch = _getch();
            if (ch == 27) { // ESC
                stoppedByEsc = true;
                stopFlag.store(true, std::memory_order_relaxed);
                break;
            }
        }
        if (!infinite) {
            duration<double> elapsedSoFar = high_resolution_clock::now() - start;
            if (elapsedSoFar.count() >= durationSeconds) {
                stopFlag.store(true, std::memory_order_relaxed);
                break;
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    for (auto& t : workers) t.join();
    auto end = high_resolution_clock::now();
    duration<double> elapsed = end - start;
    long long total = 0;
    for (auto v : results) total += v;
    std::cout << "Stopped by: " << (stoppedByEsc ? "ESC key" : "time limit") << "\n";
    std::cout << "Total time run: " << elapsed.count() << " seconds\n";
    std::cout << "CPU cores used: " << numThreads << "\n";
    std::cout << "Total numbers counted: " << total << "\n";
}
int main() {
    double duration;
    std::cout << "Enter duration in seconds to run (enter 0 for infinite): ";
    std::cin >> duration;
    runBenchmark(duration);
    return 0;
}