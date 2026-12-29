#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#include <windows.h>

#include "./TM.h"

#define LOG
#define BENCHMARK
// #define ANALYSIS // disabling analysis makes TM runtime ~3x faster on O3 !
#define LOGSTEPS // same here

int main()
{
#ifdef LOG
    if (freopen("./TMlog.txt", "w", stdout) == NULL)
        return 1;
#endif

#include "./TMDefinitions/PhaseShiftingInverter.c"

#ifdef ANALYSIS
    printf("first iteration.\n");
    printf("active state: q0\n");
#endif

#ifdef LOGSTEPS
    printf("%016b\n", TM.tape);
    printf("%016b\n\n", TM.head);
#endif
    uint64_t runCount = 0;

#ifdef BENCHMARK
    LARGE_INTEGER frequency, start, end;

    QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&start);
#endif

// to stop a magic ultra-compiler from proving the TM never halts and
// computing result at compile-time, we tell the compiler:
// "pretend these values were modified externally;
// don't assume their compile-time constant values."
#ifndef ANALYSIS
#ifndef LOGSTEPS
    __asm__ volatile("" : "+g"(TM.tape), "+g"(TM.head), "+g"(TM.activeStateIndex) : : "memory");
#endif
#endif

    while (!process_TM_machine(&TM) && runCount < 99999 /* <- so pc doesnt shit itself ♡ */)
    {
        runCount++;

#ifdef ANALYSIS
        statesRunCounts[TM.activeStateIndex]++;
        printf("iteration count: %llu\nactive state: q%d\n", runCount + 1, TM.activeStateIndex);
#endif

#ifdef LOGSTEPS
        printf("%016b\n%016b\n\n", TM.tape, TM.head);
#endif
    }

#ifdef BENCHMARK
    QueryPerformanceCounter(&end);
    double elapsed = (double)(end.QuadPart - start.QuadPart) / frequency.QuadPart;
    printf("TM runtime: %.8lf seconds\n", elapsed);
    printf("Iterations per second: %.2lf\n\n", (double)(runCount + 1) / elapsed);
#endif

#ifdef ANALYSIS
    float statesRunRatios[_countof(statesRunCounts)];
    for (size_t i = 0; i < _countof(statesRunCounts); i++)
    {
        statesRunRatios[i] = statesRunCounts[i] / (float)(runCount + 1);
        printf("q%llu active %.2f%% of the time (i.e. %llu times)\n", i, statesRunRatios[i] * 100, statesRunCounts[i]);
    }
#endif

    /*
    again, to the illusive ultra-compiler from proving the TM never halts and
    it therefore can skip the loop, we check the end states of the TM
    */
    printf("\nfinal tape: %016b\n", TM.tape);
    printf("final head: %016b\n", TM.head);
    printf("final state: q%d\n", TM.activeStateIndex);
    printf("\nmachine halted at iteration #%llu.", runCount + 1);
    return 0;
}
