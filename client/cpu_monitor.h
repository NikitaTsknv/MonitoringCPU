#ifndef CPU_MONITOR_H
#define CPU_MONITOR_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h>

// Статистика одного CPU (общая или ядра)
typedef struct {
    unsigned long long user, nice, system, idle, iowait, irq, softirq, steal, guest, guest_nice;
    unsigned long long total;      // сумма всех полей
    unsigned long long idle_all;   // idle + iowait (традиционное время простоя)
} CpuStats;

// Основной объект монитора
typedef struct {
    int num_cores;         // количество ядер (без учёта общей статистики)
    CpuStats *cores_curr;  // текущие значения для каждого ядра
    CpuStats *cores_prev;  // предыдущие значения для каждого ядра
    CpuStats total_curr;   // текущая общая статистика
    CpuStats total_prev;   // предыдущая общая статистика
    int measurements;      // сколько успешных измерений сделано (0,1,2...)
} CpuMonitor;

// Инициализация: автоопределение числа ядер, выделение памяти.
// Возвращает 0 при успехе, -1 при ошибке.
int cpu_monitor_init(CpuMonitor *monitor);

// Обновление данных из /proc/stat.
// Должна вызываться с интервалом 1 секунда для корректного расчёта.
// Возвращает 0 при успехе, -1 при ошибке.
int cpu_monitor_update(CpuMonitor *monitor);

// Получить общую загрузку CPU (в процентах, 0..100) после двух вызовов update().
// Если недостаточно данных, возвращает 0.0.
double cpu_monitor_get_total_load(const CpuMonitor *monitor);

// Получить загрузку конкретного ядра (индекс от 0 до num_cores-1) в процентах.
// Если недостаточно данных или индекс вне диапазона, возвращает 0.0.
double cpu_monitor_get_core_load(const CpuMonitor *monitor, int core);

// Освободить выделенную память.
void cpu_monitor_cleanup(CpuMonitor *monitor);

#ifdef __cplusplus
}
#endif

#endif // CPU_MONITOR_H