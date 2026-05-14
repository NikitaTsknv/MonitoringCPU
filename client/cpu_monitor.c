#include "cpu_monitor.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define PROC_STAT "/proc/stat"
#define LINE_MAX 512

// Парсинг одной строки из /proc/stat
// Формат: название_CPU user nice system idle iowait irq softirq steal guest guest_nice
static int parse_cpu_line(const char *line, CpuStats *stats) {
    int n = sscanf(line, "%*s %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu",
                   &stats->user, &stats->nice, &stats->system, &stats->idle,
                   &stats->iowait, &stats->irq, &stats->softirq, &stats->steal,
                   &stats->guest, &stats->guest_nice);
    if (n < 4) return -1;   // как минимум первые 4 поля должны быть

    // Вычисляем полное время (все поля)
    stats->total = stats->user + stats->nice + stats->system + stats->idle +
                   stats->iowait + stats->irq + stats->softirq + stats->steal +
                   stats->guest + stats->guest_nice;
    // Время простоя = idle + iowait (общепринято)
    stats->idle_all = stats->idle + stats->iowait;
    return 0;
}

// Подсчёт количества ядер CPU: строки вида "cpu0", "cpu1" и т.д.
static int count_cpu_cores(void) {
    FILE *fp = fopen(PROC_STAT, "r");
    if (!fp) return -1;
    int cores = 0;
    char line[LINE_MAX];
    while (fgets(line, sizeof(line), fp)) {
        if (strncmp(line, "cpu", 3) == 0 && (line[3] >= '0' && line[3] <= '9')) {
            cores++;
        }
    }
    fclose(fp);
    return cores;
}

// Инициализация монитора
int cpu_monitor_init(CpuMonitor *monitor) {
    if (!monitor) return -1;
    memset(monitor, 0, sizeof(CpuMonitor));

    monitor->num_cores = count_cpu_cores();
    if (monitor->num_cores <= 0) return -1;

    monitor->cores_curr = (CpuStats*)calloc(monitor->num_cores, sizeof(CpuStats));
    monitor->cores_prev = (CpuStats*)calloc(monitor->num_cores, sizeof(CpuStats));
    if (!monitor->cores_curr || !monitor->cores_prev) {
        free(monitor->cores_curr);
        free(monitor->cores_prev);
        return -1;
    }

    monitor->measurements = 0;
    // Первое чтение заполнит curr, но prev останутся нулевыми
    // Следующий вызов update скопирует curr в prev и прочитает новые curr
    return cpu_monitor_update(monitor);
}

// Обновление данных: прочитать текущее состояние /proc/stat
int cpu_monitor_update(CpuMonitor *monitor) {
    if (!monitor || !monitor->cores_curr || !monitor->cores_prev) return -1;

    FILE *fp = fopen(PROC_STAT, "r");
    if (!fp) return -1;

    char line[LINE_MAX];
    int core_idx = 0;
    int total_read = 0;
    CpuStats new_total;
    CpuStats new_cores[monitor->num_cores]; // временный буфер для новых значений ядер

    while (fgets(line, sizeof(line), fp)) {
        if (strncmp(line, "cpu", 3) != 0) continue;

        // Общая строка "cpu"
        if (line[3] == ' ' || line[3] == '\t') {
            if (parse_cpu_line(line, &new_total) == 0) {
                total_read = 1;
            }
        }
        // Строки ядер "cpu0", "cpu1" ...
        else if (line[3] >= '0' && line[3] <= '9') {
            if (core_idx < monitor->num_cores) {
                if (parse_cpu_line(line, &new_cores[core_idx]) == 0) {
                    core_idx++;
                }
            }
        }
    }
    fclose(fp);

    if (!total_read || core_idx != monitor->num_cores) {
        return -1;   // не удалось прочитать все данные
    }

    // Сохраняем текущие данные как предыдущие, если это не первое измерение
    if (monitor->measurements > 0) {
        monitor->total_prev = monitor->total_curr;
        for (int i = 0; i < monitor->num_cores; i++) {
            monitor->cores_prev[i] = monitor->cores_curr[i];
        }
    }

    // Записываем новые данные в текущие
    monitor->total_curr = new_total;
    for (int i = 0; i < monitor->num_cores; i++) {
        monitor->cores_curr[i] = new_cores[i];
    }

    // Увеличиваем счётчик измерений (не более 2, чтобы не переполнить)
    if (monitor->measurements < 2) monitor->measurements++;

    return 0;
}

// Вычисление загрузки по разнице двух статистик (в процентах)
static double compute_load(const CpuStats *prev, const CpuStats *curr) {
    unsigned long long total_delta = curr->total - prev->total;
    unsigned long long idle_delta  = curr->idle_all - prev->idle_all;
    if (total_delta == 0) return 0.0;
    return (double)(total_delta - idle_delta) * 100.0 / (double)total_delta;
}

// Общая загрузка CPU
double cpu_monitor_get_total_load(const CpuMonitor *monitor) {
    if (!monitor || monitor->measurements < 2) return 0.0;
    return compute_load(&monitor->total_prev, &monitor->total_curr);
}

// Загрузка отдельного ядра
double cpu_monitor_get_core_load(const CpuMonitor *monitor, int core) {
    if (!monitor || monitor->measurements < 2) return 0.0;
    if (core < 0 || core >= monitor->num_cores) return 0.0;
    return compute_load(&monitor->cores_prev[core], &monitor->cores_curr[core]);
}

// Освобождение памяти
void cpu_monitor_cleanup(CpuMonitor *monitor) {
    if (monitor) {
        free(monitor->cores_curr);
        free(monitor->cores_prev);
        monitor->cores_curr = NULL;
        monitor->cores_prev = NULL;
        monitor->num_cores = 0;
        monitor->measurements = 0;
    }
}