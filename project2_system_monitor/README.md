# Project 2 – Linux System Health and Resource Monitoring Manager

`system_monitor.sh` is an interactive Bash tool for monitoring CPU, memory, disk, processes and uptime. It can also generate health reports and keeps an activity log.

```bash
chmod +x system_monitor.sh
./system_monitor.sh
MONITOR_LOG=/path/to/activity.log ./system_monitor.sh   # custom log location
```

Sample output is in `samples/`: `sample_health_report.txt` and `sample_activity.log`.

## Script structure

| Section | Functions | Purpose |
|---------|-----------|---------|
| Helpers | `log_action`, `print_error`, `print_warning`, `init_log`, `require_cmd`, `confirm`, `is_valid_percentage`, `read_threshold`, `pause` | Logging, validation, confirmation prompts |
| Data collection | `get_cpu_usage`, `get_memory_stats`, `get_uptime`, `get_os_name`, `top_processes` | Reused by the screens and the report |
| Menu 1 | `show_system_info` | hostname, OS, kernel, uptime, date/time |
| Menu 2 | `monitor_cpu` | overall CPU %, load average, top processes, threshold warnings |
| Menu 3 | `monitor_memory` | total/used/available MB, utilisation %, threshold warning |
| Menu 4 | `monitor_disk` | `df` output, warns on each filesystem over the threshold |
| Menu 5 | `view_processes`, `search_process` | list processes; search by PID or (partial) name |
| Menu 6 | `terminate_process`, `is_protected_process` | safe, confirmed termination |
| Menu 7 | `generate_report` | timestamped report in a user-chosen directory |
| Menu 8/9 | `view_log`, `clear_log` | view or (after confirmation) clear the log |
| Main | `show_menu`, `main` | menu loop with `case` dispatch |

## Commands used

- `/proc/stat`: CPU usage is computed from two samples taken 1 s apart: `(total − idle) / total × 100`.
- `/proc/meminfo`: utilisation is `(MemTotal − MemAvailable) / MemTotal × 100`. `free -h` is also shown.
- `/proc/loadavg`, `nproc`: load average and core count.
- `df -P` / `df -hP`: disk usage. Pseudo filesystems (tmpfs, squashfs, overlay…) are excluded.
- `ps -eo … --sort`: process listing and search. `awk` filters out the `ps` command itself.
- `kill -TERM`, `kill -0`, `kill -KILL`: graceful termination, an alive check, then a force kill only after a second confirmation.
- `hostname`, `uname`, `/etc/os-release`, `uptime -p`, `date`: system information.

## Error handling and validation

- **Menu input:** anything other than 1–10 is rejected and logged.
- **Thresholds:** must be whole numbers from 1 to 100. The prompt repeats on bad input, and Enter keeps the current value.
- **Missing utilities:** `require_cmd` checks for `ps`, `df` and `kill` before they are used. There are fallbacks for `uptime -p`, `hostname` and `/etc/os-release`.
- **PIDs:** a PID must be numeric and must exist. The script refuses to terminate:
  - PID 1 or 2
  - the script itself or its parent shell
  - any process on the protected list (systemd, sshd, Xorg, gnome-shell, …)
  - root-owned processes, when you are not root

  A failed `kill` is reported as a permission error.
- **Report directory:** the script offers to create a missing directory and checks that it can write there. It reports a failed write.
- **Log location:** if the log can't be written, the script falls back to `/tmp`.
- **Confirmation:** required before terminating a process (and again before SIGKILL) and before clearing the log.
- **Interrupts:** Ctrl-C is trapped and logged.
