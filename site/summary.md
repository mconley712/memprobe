# Measurement summary

Pooled across every committed run. Latencies from shared
virtual machines: treat the spread as real uncertainty.

| architecture   |   runs |   fastest ns |   slowest ns |   ratio | first knee   | worst run-to-run spread   |
|:---------------|-------:|-------------:|-------------:|--------:|:-------------|:--------------------------|
| arm64-apple    |      7 |         1.06 |        155.3 |   145.8 | 3.0 MiB      | 17.9x                     |
| arm64-linux    |      8 |         1.18 |        134.7 |   114.2 | 11.5 MiB     | 20.3x                     |
| x86_64-linux   |      8 |         1.19 |        144.7 |   121.4 | 28.4 KiB     | 4.4x                      |
