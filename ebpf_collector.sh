cat << 'EOF' > ~/ebpf_collector.sh

METRICS_FILE="/tmp/ebpf_metrics.txt"
LOG_FILE="/tmp/ebpf_collector.log"

echo "[$(date)] Запуск сборщика метрик eBPF" >> "$LOG_FILE"

> "$METRICS_FILE"

sudo bpftrace -e '
tracepoint:syscalls:sys_enter_clone,
tracepoint:syscalls:sys_enter_clone3,
tracepoint:syscalls:sys_enter_fork,
tracepoint:syscalls:sys_enter_vfork,
tracepoint:syscalls:sys_enter_execve
/comm != "bpftrace"/
{
    @process_creates = count();
}

interval:s:1
{
    print(@process_creates);
}
' > "$METRICS_FILE" 2>>"$LOG_FILE" &

BPFTRACE_PID=$!
echo "[$(date)] bpftrace запущен с PID $BPFTRACE_PID" >> "$LOG_FILE"

wait $BPFTRACE_PID
EOF
