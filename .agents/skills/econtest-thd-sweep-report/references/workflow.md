# Sweep contract

CSV schema:

```csv
frequency_hz,vpp_v,id,valid,f_mhz,thd_milli_pct,fs_hz,capture_ms,flags,adc_min,adc_max
1000,0.600,29,1,1000125,11737,40040,57,0x0000,561,3390
```

For an ideal symmetric triangle wave using harmonics 2--5 only:

```text
THD = sqrt(1/3^4 + 1/5^4) * 100% = 11.809%
```

Use this only when the measurement band matches. Recommended project matrix: 1/10/25/50/100 kHz and 30/150/300/450/600 mVpp. Retain but reject high-frequency 30 mVpp rows when the frequency gate fails.

```text
source OFF -> configure/read back -> source ON -> UART measure
-> complete valid result -> source OFF/read back -> next point
```

Scope native frequency/Vpp is chain evidence. The current MCP has no native scope THD item.
