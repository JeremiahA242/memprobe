# Measurement summary

Pooled across every committed run. Latencies from shared
virtual machines: treat the spread as real uncertainty.

| architecture   |   runs |   fastest ns |   slowest ns |   ratio | first knee   | worst run-to-run spread   |
|:---------------|-------:|-------------:|-------------:|--------:|:-------------|:--------------------------|
| arm64-apple    |      5 |         1.02 |        168.7 |   166   | 3.0 MiB      | 14.1x                     |
| arm64-linux    |      6 |         1.18 |        136.8 |   116.1 | 1009.2 KiB   | 3.5x                      |
| x86_64-linux   |      6 |         1.24 |        130   |   104.9 | 28.4 KiB     | 7.6x                      |
