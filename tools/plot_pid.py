"""
plot_pid.py - Ghi du lieu 'sp,rpm,duty' tu mach qua UART va ve dap ung toc do.

Cach dung (cam CH340 vao P1, xem cong COM trong Device Manager):
  python plot_pid.py COM5                       # ghi 10 s, mach dang chay san
  python plot_pid.py COM5 --sp 200 --kp 500 --ki 3000 --kd 0 --seconds 8
        -> tu gui lenh: dat he so PID, SP, START; ghi 8 s; STOP
  python plot_pid.py --file log.csv             # ve lai tu file da ghi

Ket qua: fig/pid_response.png + log_<thoi gian>.csv
In ra: thoi gian len (10-90 %), do vot lo, sai so xac lap.
"""
import argparse, sys, time, datetime
from pathlib import Path
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

DT = 0.1  # firmware sends one line every 100 ms


def parse(lines):
    rows = []
    for ln in lines:
        p = ln.strip().split(",")
        if len(p) == 3:
            try:
                rows.append(tuple(int(x) for x in p))
            except ValueError:
                pass
    return rows


def record(port, seconds, cmds):
    import serial
    with serial.Serial(port, 9600, timeout=0.2) as s:
        started = False
        try:
            time.sleep(2.0)
            s.reset_input_buffer()
            for c in cmds:
                if c == "START": started = True
                s.write((c + "\r\n").encode())
                time.sleep(0.15)
            t0, lines = time.monotonic(), []
            while time.monotonic() - t0 < seconds:
                ln = s.readline().decode(errors="ignore")
                if ln: lines.append(ln)
            return lines
        finally:
            if started:
                s.write(b"STOP\r\n")
                s.flush()


def metrics(rows):
    if not rows: return None
    sp = [abs(r[0]) for r in rows]; n = [abs(r[1]) for r in rows]
    if sp[-1] == 0 or any(v != sp[0] for v in sp): return None
    target = sp[-1]
    t = [i * DT for i in range(len(rows))]
    def first(level):
        for ti, v in zip(t, n):
            if v >= level:
                return ti
        return None
    t10, t90 = first(0.1 * target), first(0.9 * target)
    last = n[-max(1, int(2 / DT)):]                       # last 2 s
    ss = sum(last) / len(last)
    return dict(target=target, rise=(t90 - t10) if (t10 is not None and t90 is not None) else None,
                overshoot=max(0.0, (max(n) - target) / target * 100), ss_err=target - ss)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("port", nargs="?")
    ap.add_argument("--file")
    ap.add_argument("--seconds", type=float, default=10)
    ap.add_argument("--sp", type=int); ap.add_argument("--kp", type=int)
    ap.add_argument("--ki", type=int); ap.add_argument("--kd", type=int)
    ap.add_argument("--out", default="fig/pid_response.png")
    a = ap.parse_args()
    if a.seconds <= 0: ap.error("--seconds must be positive")
    for k, limit in (("sp", 300), ("kp", 10000), ("ki", 10000), ("kd", 100)):
        value = getattr(a, k)
        if value is not None and not 0 <= value <= limit:
            ap.error("--%s must be in 0..%d (N20 SP maximum: 200)" % (k, limit))

    if a.file:
        lines = open(a.file).readlines()
    elif a.port:
        cmds = ["M1"]
        for k in ("kp", "ki", "kd"):
            if getattr(a, k) is not None:
                cmds.append("%s %d" % (k.upper(), getattr(a, k)))
        if a.sp is not None:
            cmds += ["SP %d" % a.sp, "START"]
        lines = record(a.port, a.seconds, cmds if a.sp is not None or len(cmds) > 1 else [])
        name = "log_%s.csv" % datetime.datetime.now().strftime("%H%M%S")
        open(name, "w").writelines(l if l.endswith("\n") else l + "\n" for l in lines)
        print("saved", name)
    else:
        ap.error("give a COM port or --file")

    rows = parse(lines)
    if not rows:
        sys.exit("no 'sp,rpm,duty' lines received - check COM port / START the motor")
    t = [i * DT for i in range(len(rows))]
    fig, ax1 = plt.subplots(figsize=(8, 4.2))
    ax1.plot(t, [r[0] for r in rows], "--", color="#6b7280", label="Tốc độ đặt")
    ax1.plot(t, [r[1] for r in rows], color="#2563eb", lw=2, label="Tốc độ đo")
    ax1.set_xlabel("Thời gian (s)"); ax1.set_ylabel("Tốc độ (RPM)"); ax1.grid(alpha=0.3)
    ax2 = ax1.twinx()
    ax2.plot(t, [r[2] for r in rows], color="#f59e0b", lw=1, alpha=0.8, label="Duty PWM")
    ax2.set_ylabel("Duty (−255…255)"); ax2.set_ylim(-260, 260)
    h1, l1 = ax1.get_legend_handles_labels(); h2, l2 = ax2.get_legend_handles_labels()
    ax1.legend(h1 + h2, l1 + l2, loc="lower right")
    m = metrics(rows)
    title = "Dữ liệu tốc độ và PWM (chu kỳ danh định 100 ms)"
    if a.kp is not None:
        title += "  (Kp=%.3f, Ki=%.3f, Kd=%.3f)" % (a.kp / 1000, (a.ki or 0) / 1000, (a.kd or 0) / 1000)
    ax1.set_title(title)
    Path(a.out).parent.mkdir(parents=True, exist_ok=True)
    fig.tight_layout(); fig.savefig(a.out, dpi=150)
    print("figure:", a.out)
    if not m:
        print("Metrics unavailable: require a constant nonzero target; time assumes no lost UART samples.")
    if m:
        print("set-point     : %d RPM" % m["target"])
        print("rise time     : %s" % ("%.2f s" % m["rise"] if m["rise"] is not None else "n/a"))
        print("overshoot     : %.1f %%" % m["overshoot"])
        print("steady error  : %.1f RPM" % m["ss_err"])


if __name__ == "__main__":
    main()
