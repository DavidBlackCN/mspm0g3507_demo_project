#!/usr/bin/env python3
"""Generate a Markdown THD sweep report from UART RESULT rows in CSV."""
from __future__ import annotations
import argparse, csv
from pathlib import Path

def integer(value: str) -> int:
    return int(value.strip(), 0)

def main() -> int:
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--input", required=True, type=Path)
    p.add_argument("--output", required=True, type=Path)
    p.add_argument("--theory-milli-pct", required=True, type=int)
    p.add_argument("--frequency-tolerance-pct", type=float, default=1.0)
    a = p.parse_args()
    with a.input.open(encoding="utf-8-sig", newline="") as f:
        rows = list(csv.DictReader(f))
    need = {"frequency_hz", "vpp_v", "valid", "f_mhz", "thd_milli_pct", "flags"}
    if not rows or not need.issubset(rows[0]):
        raise SystemExit("CSV must contain: " + ", ".join(sorted(need)))
    good, bad = [], []
    for r in rows:
        target, measured = float(r["frequency_hz"]), integer(r["f_mhz"]) / 1000
        r["freq_err"] = abs(measured-target)/target*100
        r["thd_err"] = abs(integer(r["thd_milli_pct"])-a.theory_milli_pct)/1000
        r["eligible"] = integer(r["valid"]) == 1 and integer(r["flags"]) == 0 and r["freq_err"] <= a.frequency_tolerance_pct
        (good if r["eligible"] else bad).append(r)
    average = sum(r["thd_err"] for r in good)/len(good) if good else 0
    maximum = max((r["thd_err"] for r in good), default=0)
    out = ["# THD 扫点测试报告", "", f"理论 THD（同一谐波带）: {a.theory_milli_pct/1000:.3f}%", "", "## 汇总", "", f"- 总点数: {len(rows)}", f"- 可统计点: {len(good)}", f"- 拒绝点: {len(bad)}", f"- 频率有效性门限: {a.frequency_tolerance_pct:g}%", f"- 平均绝对 THD 误差: {average:.3f} 个百分点", f"- 最大绝对 THD 误差: {maximum:.3f} 个百分点", "", "## 明细", "", "| f 设定 (Hz) | Vpp (V) | f MCU (Hz) | THD MCU (%) | 频率误差 (%) | THD 误差 (百分点) | 判定 |", "| ---: | ---: | ---: | ---: | ---: | ---: | --- |"]
    for r in rows:
        status = "可统计" if r["eligible"] else "拒绝：UART 无效、flags 非零或频率失锁"
        out.append(f"| {float(r['frequency_hz']):g} | {float(r['vpp_v']):.3f} | {integer(r['f_mhz'])/1000:.3f} | {integer(r['thd_milli_pct'])/1000:.3f} | {r['freq_err']:.3f} | {r['thd_err']:.3f} | {status} |")
    out += ["", "## 说明", "", "仅对可统计点计算误差；拒绝点必须保留，不能参与统计结论。"]
    a.output.write_text("\n".join(out)+"\n", encoding="utf-8")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
