#include <stdio.h>
#include <unistd.h>
#include <time.h>
#include <sys/select.h>
#include "config.h"
#include "ui.h"

#define CLEAR "\033[2J\033[H"
#define RED   "\033[31m"
#define GREEN "\033[32m"
#define RESET "\033[0m"

#define BAR_LEN 20

/* how often each sensor thread samples, in seconds */
static int mem_interval;
static int cpu_interval;
static int proc_interval;

void ui_init(int mem_sec, int cpu_sec, int proc_sec)
{
    mem_interval = mem_sec;
    cpu_interval = cpu_sec;
    proc_interval = proc_sec;
}

void ui_restore(void)
{
    printf("\nbye\n");
}

/* waits for input (q + Enter) or until timeout */
int ui_wait_key(int timeout_ms)
{
    fd_set fds;
    struct timeval tv;

    FD_ZERO(&fds);
    FD_SET(STDIN_FILENO, &fds);
    tv.tv_sec = timeout_ms / 1000;
    tv.tv_usec = 0;

    if (select(STDIN_FILENO + 1, &fds, NULL, NULL, &tv) > 0)
    {
        char buf[16];
        if (fgets(buf, sizeof(buf), stdin) != NULL)
            return buf[0];
    }
    return 0;
}

static void print_bar(long used, long total)
{
    int pct = 0;
    if (total > 0)
        pct = (int)(used * 100 / total);

    int n = pct * BAR_LEN / 100;

    printf("[");
    for (int i = 0; i < BAR_LEN; i++)
        printf(i < n ? "#" : ".");
    printf("] %d%%", pct);
}

void ui_draw(const SystemState *s, int refresh_interval_sec)
{
    char time_str[32];
    time_t now = time(NULL);
    strftime(time_str, sizeof(time_str), "%H:%M:%S", localtime(&now));

    printf(CLEAR);
    printf("=== sysmond === %s\n\n", time_str);

    printf("Memory: %ld / %ld MB  ",
           (s->mem_total - s->mem_avail) / 1024, s->mem_total / 1024);
    print_bar(s->mem_total - s->mem_avail, s->mem_total);
    printf("  (every %ds)\n", mem_interval);

    printf("Swap:   %ld / %ld MB  ",
           (s->swap_total - s->swap_free) / 1024, s->swap_total / 1024);
    print_bar(s->swap_total - s->swap_free, s->swap_total);
    printf("\n\n");

    printf("CPU load: %.2f  %.2f  %.2f  (1m 5m 15m)  (every %ds)\n",
           s->load1, s->load5, s->load15, cpu_interval);
    printf("Processes: %d  (every %ds)\n\n", s->total_procs, proc_interval);

    if (s->load1 > ALERT_THRESHOLD)
        printf(RED "ALERT: load %.2f is above %.2f" RESET "\n", s->load1, ALERT_THRESHOLD);
    else
        printf(GREEN "load OK" RESET "\n");

    printf("\nrefresh every %ds, type q + Enter to quit\n", refresh_interval_sec);
    fflush(stdout);
}
