#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/stat.h>
#include <stdbool.h>
#include <time.h>
#include "config.h"
#include <dirent.h>
#include <errno.h>
#include <ctype.h>
#include <unistd.h>
#include <sys/wait.h>
#include <signal.h>
#include "mem_sensor.h"
#include "cpu_sensor.h"
#include "proc_sensor.h"
#include "system_state.h"
#include "mem_sensor.h"
#include "cpu_sensor.h"
#include "proc_sensor.h"
#include "alert_thread.h"
#include "ui.h"
#include <pthread.h>
#include <stdint.h>

enum {
    MEM_THREAD_ID = 0,
    CPU_THREAD_ID,
    PROC_THREAD_ID,
    ALERT_THREAD_ID,
    THREAD_COUNT /* always last: equals the number of threads (4) */
};



static pthread_t threads[THREAD_COUNT];

int main_loop(int refresh_interval_sec)
{
    while (1)
    {
        SystemState snapshot = system_state_snapshot();
        ui_draw(&snapshot, refresh_interval_sec);

        int key = ui_wait_key(refresh_interval_sec * 1000);
        if (key == 'q' || key == 'Q' || key == 3 /* Ctrl+C */)
        {
            return 0;
        }
    }
}


void ensure_output_dir_exists() {
    mkdir(OUTPUT_FOLDER, 0755);
}


void wait_all_threads() {
    for (int i = 0; i < THREAD_COUNT; i++) {
        pthread_join(threads[i], NULL);
    }
}

/* Returns 0 on success, -1 if any thread failed to start. */
int start_worker_threads(int mem_interval_sec, int cpu_interval_sec, int proc_interval_sec){
    int ret;

    ret = pthread_create(&threads[MEM_THREAD_ID], NULL, mem_worker_thread, (void *)(intptr_t)mem_interval_sec);
    if (ret != 0) {
        fprintf(stderr, "Failed to create mem thread: %s\n", strerror(ret));
        return -1;
    }

    ret = pthread_create(&threads[CPU_THREAD_ID], NULL, cpu_worker_thread, (void *)(intptr_t)cpu_interval_sec);
    if (ret != 0) {
        fprintf(stderr, "Failed to create cpu thread: %s\n", strerror(ret));
        return -1;
    }

    ret = pthread_create(&threads[PROC_THREAD_ID], NULL, proc_worker_thread, (void *)(intptr_t)proc_interval_sec);
    if (ret != 0) {
        fprintf(stderr, "Failed to create proc thread: %s\n", strerror(ret));
        return -1;
    }

    ret = pthread_create(&threads[ALERT_THREAD_ID], NULL, alert_worker_thread, NULL);
    if (ret != 0) {
        fprintf(stderr, "Failed to create alert thread: %s\n", strerror(ret));
        return -1;
    }

    return 0;
}

void shutdown() {
    ui_restore();

    /* The threads loop forever, so stop them before joining.
       They are cancelled at sleep() / pthread_cond_wait(). */
    for (int i = 0; i < THREAD_COUNT; i++) {
        pthread_cancel(threads[i]);
    }

    wait_all_threads();
}


int main(int argc, char *argv[])
{
    int mem_interval_sec  = MEM_SAMPLE_INTERVAL_SEC;
    int cpu_interval_sec  = CPU_SAMPLE_INTERVAL_SEC;
    int proc_interval_sec = PROC_SAMPLE_INTERVAL_SEC;

    /* Usage: sysmond [mem_sec [cpu_sec [proc_sec]]] */
    if (argc > 1) mem_interval_sec  = atoi(argv[1]);
    if (argc > 2) cpu_interval_sec  = atoi(argv[2]);
    if (argc > 3) proc_interval_sec = atoi(argv[3]);

    ensure_output_dir_exists();

    system_state_init();

    puts("Starting sysmond...");

    if (start_worker_threads(mem_interval_sec, cpu_interval_sec, proc_interval_sec) != 0)
    {
        return 1;
    }

    //to ensure system state is updated
    sleep(1);

    ui_init(mem_interval_sec, cpu_interval_sec, proc_interval_sec);

    main_loop(UI_REFRESH_INTERVAL_SEC);

    // program exitted
    shutdown();

    return 0;
   
}