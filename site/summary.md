# Measurement summary

Pooled across every committed run. Latencies from shared
virtual machines: treat the spread as real uncertainty.

| architecture   |   runs |   fastest ns |   slowest ns |   ratio | first knee   | worst run-to-run spread   |
|:---------------|-------:|-------------:|-------------:|--------:|:-------------|:--------------------------|
| arm64-apple    |      3 |         1.02 |        160.8 |   158.3 | 3.0 MiB      | 14.1x                     |
| arm64-linux    |      3 |         1.18 |        135.4 |   115   | 1009.2 KiB   | 3.5x                      |
| x86_64-linux   |      3 |         1.24 |        125.7 |   101.4 | 28.4 KiB     | 6.0x                      |
