#!/usr/bin/env bash
#
# Linux System Health and Resource Monitoring Manager
# ---------------------------------------------------
# Interactive menu-driven tool that monitors CPU, memory, disk, processes
# and uptime, generates timestamped health reports and keeps an activity log.
#
# Usage: ./system_monitor.sh
#   Environment overrides:
#     MONITOR_LOG   path of the activity log (default: ./logs/activity.log)
#

# ------------------------------------------------------------------
# Configuration and defaults
# ------------------------------------------------------------------
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
LOG_FILE="${MONITOR_LOG:-$SCRIPT_DIR/logs/activity.log}"

CPU_THRESHOLD=80     # percent; user can change from the CPU menu
MEM_THRESHOLD=80     # percent; user can change from the memory menu
DISK_THRESHOLD=90    # percent; user can change from the disk menu

# Process names that must never be terminated by this tool.
PROTECTED_NAMES=(systemd init kthreadd sshd dbus-daemon dbus-broker Xorg Xwayland
                 gnome-shell systemd-journald systemd-logind systemd-udevd
                 NetworkManager polkitd login gdm sddm lightdm)

# Colours (disabled when output is not a terminal)
if [[ -t 1 ]]; then
    RED=$'\e[31m'; GREEN=$'\e[32m'; YELLOW=$'\e[33m'; BOLD=$'\e[1m'; RESET=$'\e[0m'
else
    RED=""; GREEN=""; YELLOW=""; BOLD=""; RESET=""
fi

# ------------------------------------------------------------------
# Helper functions
# ------------------------------------------------------------------

# Append a timestamped entry to the activity log.
# $1 = level (INFO/WARNING/ERROR), $2 = message
log_action() {
    local level="$1" message="$2"
    printf '%s [%s] %s\n' "$(date '+%Y-%m-%d %H:%M:%S')" "$level" "$message" >> "$LOG_FILE" 2>/dev/null
}

# Print helpers that also write to the log where relevant.
print_error()   { echo "${RED}ERROR:${RESET} $1" >&2; log_action "ERROR" "$1"; }
print_warning() { echo "${YELLOW}WARNING:${RESET} $1"; log_action "WARNING" "$1"; }
print_ok()      { echo "${GREEN}$1${RESET}"; }
print_header()  { echo; echo "${BOLD}===== $1 =====${RESET}"; }

# Make sure the log directory/file can be written; fall back to /tmp if not.
init_log() {
    local dir
    dir="$(dirname "$LOG_FILE")"
    if ! mkdir -p "$dir" 2>/dev/null || ! touch "$LOG_FILE" 2>/dev/null; then
        echo "${YELLOW}WARNING:${RESET} Cannot write to $LOG_FILE, using /tmp instead."
        LOG_FILE="/tmp/system_monitor_activity_$USER.log"
        touch "$LOG_FILE" 2>/dev/null || { echo "${RED}ERROR:${RESET} No writable log location."; exit 1; }
    fi
}

# Return 0 if a command exists, otherwise report it and return 1.
require_cmd() {
    if ! command -v "$1" >/dev/null 2>&1; then
        print_error "Required command '$1' is not available on this system."
        return 1
    fi
    return 0
}

# Wait for the user before returning to the menu.
pause() {
    echo
    read -r -p "Press Enter to return to the menu..." _
}

# Ask yes/no; returns 0 only for y/yes.
confirm() {
    local answer
    read -r -p "$1 [y/N]: " answer
    [[ "${answer,,}" == "y" || "${answer,,}" == "yes" ]]
}

# Validate that $1 is an integer between 1 and 100.
is_valid_percentage() {
    [[ "$1" =~ ^[0-9]+$ ]] && (( 10#$1 >= 1 && 10#$1 <= 100 ))
}

# Prompt for a threshold. Keeps the current value on empty input.
# $1 = label, $2 = current value. Prints the chosen value on stdout.
read_threshold() {
    local label="$1" current="$2" value
    while true; do
        read -r -p "Enter $label warning threshold in % (1-100) [current: $current]: " value
        if [[ -z "$value" ]]; then
            echo "$current"; return
        fi
        if is_valid_percentage "$value"; then
            echo "$((10#$value))"; return
        fi
        echo "${RED}Invalid threshold '$value'. Please enter a whole number from 1 to 100.${RESET}" >&2
    done
}

# ------------------------------------------------------------------
# Data collection functions (used by both screens and reports)
# ------------------------------------------------------------------

# Overall CPU usage (%) measured over one second from /proc/stat.
get_cpu_usage() {
    local user1 nice1 sys1 idle1 iow1 irq1 sirq1 steal1
    local user2 nice2 sys2 idle2 iow2 irq2 sirq2 steal2
    if [[ ! -r /proc/stat ]]; then
        echo "N/A"; return 1
    fi
    read -r _ user1 nice1 sys1 idle1 iow1 irq1 sirq1 steal1 _ < /proc/stat
    sleep 1
    read -r _ user2 nice2 sys2 idle2 iow2 irq2 sirq2 steal2 _ < /proc/stat
    local idle=$(( (idle2 + iow2) - (idle1 + iow1) ))
    local total=$(( (user2+nice2+sys2+idle2+iow2+irq2+sirq2+steal2) - (user1+nice1+sys1+idle1+iow1+irq1+sirq1+steal1) ))
    if (( total <= 0 )); then
        echo "0"; return 0
    fi
    echo $(( (100 * (total - idle)) / total ))
}

# Memory figures in MB from /proc/meminfo: "total used available percent".
get_memory_stats() {
    if [[ ! -r /proc/meminfo ]]; then
        return 1
    fi
    awk '/^MemTotal:/ {t=$2} /^MemAvailable:/ {a=$2}
         END { if (t == 0) exit 1;
               u = t - a;
               printf "%d %d %d %d\n", t/1024, u/1024, a/1024, (u*100)/t }' /proc/meminfo
}

# Human-readable uptime.
get_uptime() {
    if uptime -p >/dev/null 2>&1; then
        uptime -p
    elif [[ -r /proc/uptime ]]; then
        awk '{ s=int($1); printf "up %d days, %d hours, %d minutes\n", s/86400, (s%86400)/3600, (s%3600)/60 }' /proc/uptime
    else
        echo "unknown"
    fi
}

# Operating system name.
get_os_name() {
    if [[ -r /etc/os-release ]]; then
        # shellcheck disable=SC1091
        ( . /etc/os-release && echo "${PRETTY_NAME:-$NAME}" )
    else
        uname -o 2>/dev/null || echo "Unknown"
    fi
}

# Print the header plus the top N processes sorted by a ps field, hiding
# the ps command used to collect the data. $1=N $2=sort field $3=columns
# (the last column must be comm).
top_processes() {
    local count="$1" sort_key="$2" columns="$3"
    ps -eo "$columns" --sort="-$sort_key" 2>/dev/null |
        awk -v n="$count" 'NR == 1 { print; next } $NF != "ps" && c < n { print; c++ }'
}

# ------------------------------------------------------------------
# Menu option 1: system information
# ------------------------------------------------------------------
show_system_info() {
    print_header "SYSTEM INFORMATION"
    printf '%-18s %s\n' "Hostname:"        "$(hostname 2>/dev/null || cat /etc/hostname 2>/dev/null || echo unknown)"
    printf '%-18s %s\n' "Operating system:" "$(get_os_name)"
    printf '%-18s %s\n' "Kernel version:"  "$(uname -r)"
    printf '%-18s %s\n' "Architecture:"    "$(uname -m)"
    printf '%-18s %s\n' "Uptime:"          "$(get_uptime)"
    printf '%-18s %s\n' "Date and time:"   "$(date '+%A %d %B %Y, %H:%M:%S %Z')"
    printf '%-18s %s\n' "Logged-in user:"  "$USER"
    log_action "INFO" "Viewed system information"
}

# ------------------------------------------------------------------
# Menu option 2: CPU utilisation
# ------------------------------------------------------------------
monitor_cpu() {
    print_header "CPU UTILIZATION"
    CPU_THRESHOLD=$(read_threshold "CPU" "$CPU_THRESHOLD")

    local cores load usage
    cores=$(nproc 2>/dev/null || grep -c ^processor /proc/cpuinfo)
    load=$(cut -d' ' -f1-3 /proc/loadavg 2>/dev/null || echo "N/A")
    echo "Measuring CPU usage..."
    usage=$(get_cpu_usage)

    printf '%-22s %s\n' "CPU cores:" "$cores"
    printf '%-22s %s\n' "Load average (1/5/15):" "$load"
    printf '%-22s %s%%\n' "Overall CPU usage:" "$usage"
    printf '%-22s %s%%\n' "Warning threshold:" "$CPU_THRESHOLD"

    if [[ "$usage" =~ ^[0-9]+$ ]] && (( usage >= CPU_THRESHOLD )); then
        print_warning "Overall CPU usage ${usage}% exceeds threshold ${CPU_THRESHOLD}%"
    else
        print_ok "Overall CPU usage is below the threshold."
    fi

    require_cmd ps || return
    echo
    echo "${BOLD}Top 10 processes by CPU usage:${RESET}"
    top_processes 10 %cpu pid,user,%cpu,%mem,comm

    # Individual processes above the threshold (excluding the short-lived
    # ps command itself, whose lifetime average is always inflated)
    local hogs
    hogs=$(ps -eo pid=,%cpu=,comm= --sort=-%cpu | awk -v t="$CPU_THRESHOLD" '$2+0 >= t && $3 != "ps"')
    if [[ -n "$hogs" ]]; then
        echo
        while read -r pid cpu name; do
            print_warning "Process $name (PID $pid) is using ${cpu}% CPU (threshold ${CPU_THRESHOLD}%)"
        done <<< "$hogs"
    fi
    log_action "INFO" "CPU check: usage=${usage}% threshold=${CPU_THRESHOLD}%"
}

# ------------------------------------------------------------------
# Menu option 3: memory utilisation
# ------------------------------------------------------------------
monitor_memory() {
    print_header "MEMORY UTILIZATION"
    MEM_THRESHOLD=$(read_threshold "memory" "$MEM_THRESHOLD")

    local stats total used avail pct
    if ! stats=$(get_memory_stats); then
        print_error "Unable to read memory information from /proc/meminfo."
        return
    fi
    read -r total used avail pct <<< "$stats"

    printf '%-20s %s MB\n' "Total memory:" "$total"
    printf '%-20s %s MB\n' "Used memory:" "$used"
    printf '%-20s %s MB\n' "Available memory:" "$avail"
    printf '%-20s %s%%\n' "Utilization:" "$pct"
    printf '%-20s %s%%\n' "Warning threshold:" "$MEM_THRESHOLD"

    if (( pct >= MEM_THRESHOLD )); then
        print_warning "Memory utilization ${pct}% exceeds threshold ${MEM_THRESHOLD}%"
    else
        print_ok "Memory utilization is below the threshold."
    fi

    if command -v free >/dev/null 2>&1; then
        echo
        free -h
    fi
    if command -v ps >/dev/null 2>&1; then
        echo
        echo "${BOLD}Top 5 processes by memory usage:${RESET}"
        top_processes 5 %mem pid,user,%mem,rss,comm
    fi
    log_action "INFO" "Memory check: used=${used}MB/${total}MB (${pct}%) threshold=${MEM_THRESHOLD}%"
}

# ------------------------------------------------------------------
# Menu option 4: disk utilisation
# ------------------------------------------------------------------
monitor_disk() {
    print_header "DISK UTILIZATION"
    require_cmd df || return
    DISK_THRESHOLD=$(read_threshold "disk" "$DISK_THRESHOLD")

    # Ignore pseudo filesystems that are always "full" or meaningless.
    local excludes=(-x tmpfs -x devtmpfs -x squashfs -x overlay -x efivarfs)
    df -hP "${excludes[@]}" 2>/dev/null || df -hP

    echo
    local warned=0
    while read -r fs size used avail pct mount; do
        pct="${pct%\%}"
        [[ "$pct" =~ ^[0-9]+$ ]] || continue
        if (( pct >= DISK_THRESHOLD )); then
            print_warning "Filesystem $fs mounted on $mount is ${pct}% full (threshold ${DISK_THRESHOLD}%)"
            warned=1
        fi
    done < <(df -P "${excludes[@]}" 2>/dev/null | tail -n +2)

    (( warned == 0 )) && print_ok "All filesystems are below ${DISK_THRESHOLD}% utilization."
    log_action "INFO" "Disk check: threshold=${DISK_THRESHOLD}% warnings=$warned"
}

# ------------------------------------------------------------------
# Menu option 5: view and search processes
# ------------------------------------------------------------------
view_processes() {
    print_header "RUNNING PROCESSES"
    require_cmd ps || return

    echo "Total running processes: $(ps -e --no-headers | wc -l)"
    echo
    echo "${BOLD}Top 15 processes by CPU usage:${RESET}"
    top_processes 15 %cpu pid,user,%cpu,%mem,stat,comm
    log_action "INFO" "Viewed running processes"

    echo
    local query
    read -r -p "Search for a process by name or PID (leave blank to skip): " query
    [[ -z "$query" ]] && return
    search_process "$query"
}

# Search by numeric PID or by (partial, case-insensitive) name.
search_process() {
    local query="$1" result
    if [[ "$query" =~ ^[0-9]+$ ]]; then
        result=$(ps -o pid,user,%cpu,%mem,stat,etime,comm -p "$query" 2>/dev/null)
        if [[ $(wc -l <<< "$result") -lt 2 ]]; then
            print_error "No process found with PID $query."
            return 1
        fi
    else
        # Header plus every process whose command name matches the query.
        result=$(ps -eo pid,user,%cpu,%mem,stat,etime,comm | awk -v q="${query,,}" 'NR==1 || index(tolower($7), q)')
        if [[ $(wc -l <<< "$result") -lt 2 ]]; then
            print_error "No process found matching name '$query'."
            return 1
        fi
    fi
    echo "$result"
    log_action "INFO" "Searched processes for '$query' ($(( $(wc -l <<< "$result") - 1 )) match(es))"
}

# ------------------------------------------------------------------
# Menu option 6: terminate a process
# ------------------------------------------------------------------

# Return 0 if the PID must not be terminated, printing the reason.
is_protected_process() {
    local pid="$1" name="$2" owner="$3" p
    if (( pid <= 2 )); then
        echo "PID $pid is a core system process."; return 0
    fi
    if (( pid == $$ || pid == PPID )); then
        echo "PID $pid is this monitoring script or its parent shell."; return 0
    fi
    for p in "${PROTECTED_NAMES[@]}"; do
        if [[ "$name" == "$p" ]]; then
            echo "'$name' is a protected system process."; return 0
        fi
    done
    if [[ "$owner" == "root" && $EUID -ne 0 ]]; then
        echo "Process is owned by root and you do not have permission to terminate it."; return 0
    fi
    return 1
}

terminate_process() {
    print_header "TERMINATE A PROCESS"
    require_cmd ps || return
    require_cmd kill || return

    local pid
    read -r -p "Enter the PID of the process to terminate: " pid
    if [[ ! "$pid" =~ ^[0-9]+$ ]]; then
        print_error "Invalid PID '$pid'. A PID must be a positive whole number."
        return
    fi
    pid=$((10#$pid))

    local info name owner
    info=$(ps -o user=,comm= -p "$pid" 2>/dev/null)
    if [[ -z "$info" ]]; then
        print_error "No running process with PID $pid."
        return
    fi
    read -r owner name <<< "$info"

    ps -o pid,user,%cpu,%mem,etime,comm -p "$pid"
    echo

    local reason
    if reason=$(is_protected_process "$pid" "$name" "$owner"); then
        print_error "Refusing to terminate PID $pid ($name): $reason"
        return
    fi

    if ! confirm "Are you sure you want to terminate '$name' (PID $pid)?"; then
        echo "Termination cancelled."
        log_action "INFO" "Cancelled termination of $name (PID $pid)"
        return
    fi

    # Try a graceful SIGTERM first, escalate to SIGKILL only if confirmed.
    if ! kill -TERM "$pid" 2>/dev/null; then
        print_error "Failed to send SIGTERM to PID $pid (insufficient permissions or process ended)."
        return
    fi
    sleep 1
    if kill -0 "$pid" 2>/dev/null; then
        print_warning "Process $pid is still running after SIGTERM."
        if confirm "Force kill with SIGKILL?"; then
            if kill -KILL "$pid" 2>/dev/null; then
                print_ok "Process $name (PID $pid) force-killed."
                log_action "INFO" "Force-killed process $name (PID $pid)"
            else
                print_error "Failed to force-kill PID $pid."
            fi
        fi
    else
        print_ok "Process $name (PID $pid) terminated successfully."
        log_action "INFO" "Terminated process $name (PID $pid)"
    fi
}

# ------------------------------------------------------------------
# Menu option 7: generate a health report
# ------------------------------------------------------------------
generate_report() {
    print_header "GENERATE SYSTEM HEALTH REPORT"
    local dir
    read -r -p "Directory to save the report in [default: $SCRIPT_DIR/reports]: " dir
    dir="${dir:-$SCRIPT_DIR/reports}"
    dir="${dir/#\~/$HOME}"     # expand a leading ~

    if [[ ! -d "$dir" ]]; then
        if confirm "Directory '$dir' does not exist. Create it?"; then
            if ! mkdir -p "$dir" 2>/dev/null; then
                print_error "Cannot create directory '$dir' (check permissions)."
                return
            fi
        else
            echo "Report generation cancelled."
            return
        fi
    fi
    if [[ ! -w "$dir" ]]; then
        print_error "Directory '$dir' is not writable."
        return
    fi

    local stamp report
    stamp=$(date '+%Y%m%d_%H%M%S')
    report="$dir/health_report_$stamp.txt"
    echo "Collecting data..."

    local cpu mem total used avail pct
    cpu=$(get_cpu_usage)
    mem=$(get_memory_stats) && read -r total used avail pct <<< "$mem"

    {
        echo "=================================================="
        echo "           SYSTEM HEALTH REPORT"
        echo "=================================================="
        echo "Generated : $(date '+%Y-%m-%d %H:%M:%S %Z')"
        echo "Hostname  : $(hostname 2>/dev/null)"
        echo "OS        : $(get_os_name)"
        echo "Kernel    : $(uname -r)"
        echo "Uptime    : $(get_uptime)"
        echo
        echo "---------------- CPU ----------------"
        echo "Cores          : $(nproc 2>/dev/null)"
        echo "Load average   : $(cut -d' ' -f1-3 /proc/loadavg 2>/dev/null)"
        echo "CPU usage      : ${cpu}%  (threshold ${CPU_THRESHOLD}%)"
        [[ "$cpu" =~ ^[0-9]+$ ]] && (( cpu >= CPU_THRESHOLD )) && echo "STATUS         : WARNING - above threshold" || echo "STATUS         : OK"
        echo
        echo "Top 5 CPU processes:"
        top_processes 5 %cpu pid,user,%cpu,%mem,comm
        echo
        echo "--------------- MEMORY --------------"
        if [[ -n "$mem" ]]; then
            echo "Total          : ${total} MB"
            echo "Used           : ${used} MB"
            echo "Available      : ${avail} MB"
            echo "Utilization    : ${pct}%  (threshold ${MEM_THRESHOLD}%)"
            (( pct >= MEM_THRESHOLD )) && echo "STATUS         : WARNING - above threshold" || echo "STATUS         : OK"
        else
            echo "Memory information unavailable."
        fi
        echo
        echo "---------------- DISK ---------------"
        df -hP -x tmpfs -x devtmpfs -x squashfs -x overlay -x efivarfs 2>/dev/null
        echo
        df -P -x tmpfs -x devtmpfs -x squashfs -x overlay -x efivarfs 2>/dev/null | tail -n +2 |
            awk -v t="$DISK_THRESHOLD" '{p=$5; sub("%","",p); if (p+0 >= t) printf "WARNING: %s (%s) is %s%% full\n", $1, $6, p}'
        echo
        echo "------------- PROCESSES -------------"
        echo "Running processes: $(ps -e --no-headers 2>/dev/null | wc -l)"
        echo "=================================================="
    } > "$report" 2>/dev/null

    if [[ -s "$report" ]]; then
        print_ok "Report saved to: $report"
        log_action "INFO" "Generated health report $report"
    else
        print_error "Failed to write report to $report."
    fi
}

# ------------------------------------------------------------------
# Menu options 8 and 9: activity log
# ------------------------------------------------------------------
view_log() {
    print_header "ACTIVITY HISTORY"
    if [[ ! -s "$LOG_FILE" ]]; then
        echo "The activity log is empty."
        return
    fi
    echo "Log file: $LOG_FILE"
    echo "Entries : $(wc -l < "$LOG_FILE")"
    echo
    cat "$LOG_FILE"
}

clear_log() {
    print_header "CLEAR ACTIVITY LOG"
    if [[ ! -s "$LOG_FILE" ]]; then
        echo "The activity log is already empty."
        return
    fi
    if confirm "This will permanently erase $(wc -l < "$LOG_FILE") log entries. Continue?"; then
        if : > "$LOG_FILE" 2>/dev/null; then
            print_ok "Activity log cleared."
            log_action "INFO" "Activity log cleared by $USER"
        else
            print_error "Unable to clear $LOG_FILE (permission denied)."
        fi
    else
        echo "Clear cancelled."
    fi
}

# ------------------------------------------------------------------
# Main menu
# ------------------------------------------------------------------
show_menu() {
    echo
    echo "${BOLD}====== LINUX SYSTEM HEALTH MONITOR ======${RESET}"
    echo " 1. Display system information"
    echo " 2. Monitor CPU utilization"
    echo " 3. Monitor memory utilization"
    echo " 4. Monitor disk utilization"
    echo " 5. View and search running processes"
    echo " 6. Terminate a process"
    echo " 7. Generate a system health report"
    echo " 8. View activity history"
    echo " 9. Clear activity log"
    echo "10. Exit"
    echo "========================================="
}

main() {
    if [[ "$(uname -s)" != "Linux" ]]; then
        echo "This tool is designed for Linux systems only." >&2
        exit 1
    fi
    init_log
    log_action "INFO" "Session started by $USER"
    trap 'echo; log_action "INFO" "Session interrupted"; exit 130' INT

    local choice
    while true; do
        show_menu
        read -r -p "Select an option [1-10]: " choice || { echo; break; }
        case "$choice" in
            1)  show_system_info ;;
            2)  monitor_cpu ;;
            3)  monitor_memory ;;
            4)  monitor_disk ;;
            5)  view_processes ;;
            6)  terminate_process ;;
            7)  generate_report ;;
            8)  view_log ;;
            9)  clear_log ;;
            10) echo "Goodbye."; log_action "INFO" "Session ended"; exit 0 ;;
            *)  print_error "Invalid menu selection '$choice'. Please choose a number from 1 to 10."
                continue ;;
        esac
        pause
    done
    log_action "INFO" "Session ended (end of input)"
}

main "$@"
