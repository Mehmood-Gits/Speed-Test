#include <stdio.h>
#include <stdlib.h>
#include <windows.h>
#include <conio.h>
#define CHUNK 20000000LL
typedef struct {
    volatile LONG* stopFlag;
    long long result;
} WorkerArgs;
DWORD WINAPI countWorker(LPVOID param) {
    WorkerArgs* args = (WorkerArgs*)param;
    volatile long long dummy = 0;
    long long localCount = 0;
    while (!*(args->stopFlag)) {
        for (long long i = 0; i < CHUNK; i++) {
            dummy++;
            localCount++;
        }
    }
    args->result = localCount;
    return 0;
}
int main(void) {
    double durationSeconds;
    printf("Enter duration in seconds to run (enter 0 for infinite): ");
    scanf("%lf", &durationSeconds);
    int infinite = (durationSeconds <= 0);
    SYSTEM_INFO sysInfo;
    GetSystemInfo(&sysInfo);
    DWORD numThreads = sysInfo.dwNumberOfProcessors;
    if (numThreads == 0) numThreads = 1;
    if (numThreads > 64) numThreads = 64;
    volatile LONG stopFlag = 0;
    HANDLE* handles = (HANDLE*)malloc(sizeof(HANDLE) * numThreads);
    WorkerArgs* args = (WorkerArgs*)malloc(sizeof(WorkerArgs) * numThreads);
    LARGE_INTEGER freq, start, end;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&start);
    for (DWORD i = 0; i < numThreads; i++) {
        args[i].stopFlag = &stopFlag;
        args[i].result = 0;
        handles[i] = CreateThread(NULL, 0, countWorker, &args[i], 0, NULL);
    }
    int stoppedByEsc = 0;
    while (1) {
        if (_kbhit()) {
            int ch = _getch();
            if (ch == 27) { // ESC
                stoppedByEsc = 1;
                InterlockedExchange(&stopFlag, 1);
                break;
            }
        }
        if (!infinite) {
            QueryPerformanceCounter(&end);
            double elapsedSoFar = (double)(end.QuadPart - start.QuadPart) / (double)freq.QuadPart;
            if (elapsedSoFar >= durationSeconds) {
                InterlockedExchange(&stopFlag, 1);
                break;
            }
        }
        Sleep(1);
    }
    WaitForMultipleObjects(numThreads, handles, TRUE, INFINITE);
    QueryPerformanceCounter(&end);
    double elapsed = (double)(end.QuadPart - start.QuadPart) / (double)freq.QuadPart;
    long long total = 0;
    for (DWORD i = 0; i < numThreads; i++) {
        total += args[i].result;
        CloseHandle(handles[i]);
    }
    free(handles);
    free(args);
    printf("Stopped by: %s\n", stoppedByEsc ? "ESC key" : "time limit");
    printf("Total time run: %.4f seconds\n", elapsed);
    printf("CPU cores used: %lu\n", numThreads);
    printf("Total numbers counted: %lld\n", total);
    return 0;
}