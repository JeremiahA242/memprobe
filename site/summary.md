# Measurement summary

Pooled across every committed run. Latencies from shared
virtual machines: treat the spread as real uncertainty.

| architecture   |   runs |   fastest ns |   slowest ns |   ratio | first knee   | worst run-to-run spread   |
|:---------------|-------:|-------------:|-------------:|--------:|:-------------|:--------------------------|
| arm64-apple    |      1 |         1    |        160.2 |   159.6 | 17.9 MiB     | 1.0x                      |
| arm64-linux    |      1 |         1.18 |        135.4 |   115   | 1009.2 KiB   | 1.0x                      |
| x86_64-linux   |      1 |         1.24 |        125.7 |   101.4 | 28.4 KiB     | 1.0x                      |
