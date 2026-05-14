#include "cpu_monitor.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <signal.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define UDP_PORT 1234
#define UDP_SERVER "127.0.0.1"
#define SEND_INTERVAL_SEC 1

static volatile int running = 1;

void handle_sigint(int sig) {
    (void)sig;
    running = 0;
}

void* sender_thread(void *arg) {
    int per_core = *(int*)arg;
    CpuMonitor monitor;

    if (cpu_monitor_init(&monitor) != 0) {
        fprintf(stderr, "Failed to init CPU monitor\n");
        return NULL;
    }

    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        perror("socket");
        cpu_monitor_cleanup(&monitor);
        return NULL;
    }

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(UDP_PORT);
    inet_pton(AF_INET, UDP_SERVER, &addr.sin_addr);

    char buffer[1024];

    while (running) {
        sleep(SEND_INTERVAL_SEC);

        if (cpu_monitor_update(&monitor) != 0) {
            fprintf(stderr, "Failed to read /proc/stat\n");
            continue;
        }

        if (!per_core) {
            double load = cpu_monitor_get_total_load(&monitor);
            snprintf(buffer, sizeof(buffer), "C:%.2f", load);
        } else {
            buffer[0] = '\0';
            for (int i = 0; i < monitor.num_cores; ++i) {
                double load = cpu_monitor_get_core_load(&monitor, i);
                char tmp[32];
                snprintf(tmp, sizeof(tmp), "C%d:%.2f ", i, load);
                strcat(buffer, tmp);
            }
            // удаляем последний пробел
            size_t len = strlen(buffer);
            if (len > 0 && buffer[len-1] == ' ') buffer[len-1] = '\0';
        }

        sendto(sock, buffer, strlen(buffer), 0, (struct sockaddr*)&addr, sizeof(addr));
    }

    close(sock);
    cpu_monitor_cleanup(&monitor);
    return NULL;
}

int main(int argc, char *argv[]) {
    int per_core = 0;
    if (argc > 1 && (strcmp(argv[1], "-p") == 0 || strcmp(argv[1], "--per-core") == 0)) {
        per_core = 1;
    }

    signal(SIGINT, handle_sigint);

    pthread_t tid;
    if (pthread_create(&tid, NULL, sender_thread, &per_core) != 0) {
        perror("pthread_create");
        return 1;
    }

    pthread_join(tid, NULL);
    return 0;
}