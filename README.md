# Лабораторная работа №3: eBPF + Prometheus + Grafana

## Цель
Настроить современный стек Observability — собрать метрики ядра Linux через eBPF, экспортировать их через кастомный C++ HTTP-сервер, визуализировать в Grafana через Prometheus.

## Задача
1. Взять счётчики eBPF из лабораторной №2 (tracepoints `sys_enter_clone`, `sys_enter_fork`, `sys_enter_execve`).
2. Написать кастомный HTTP-экспортер на **C++**.
3. Развернуть Prometheus + Grafana в **Docker** на хосте.
4. Настроить дашборд Grafana для визуализации метрик eBPF.

## Установка и компиляция

```bash
sudo apt update
sudo apt install -y bpftrace build-essential g++ docker.io docker-compose-plugin
sudo usermod -aG docker $USER
newgrp docker
```

### Компиляция
```bash
g++ -O2 -std=c++17 -pthread -o ebpf_exporter ebpf_exporter.cpp
chmod +x ebpf_collector.sh
```

### Запуск
```bash
sudo ./ebpf_collector.sh
./ebpf_exporter
docker compose up -d
```

### Проверка
```bash
cat /tmp/ebpf_metrics.txt
curl http://localhost:9100/metrics
HELP process_creates_total Total number of process creations detected by eBPF
TYPE process_creates_total counter
process_creates_total 90
```
