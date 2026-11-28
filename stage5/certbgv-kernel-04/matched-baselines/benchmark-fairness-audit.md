# Benchmark fairness audit

All thirty formal records use `m=21845, p=193, r=1, bits=300, c=3`, ten encrypted tri-state inputs packed into the same 1024-slot batch, one `s^2→s` key-switch matrix, `OMP_NUM_THREADS=1`, and no phase extraction, trace certificate, or per-node audit I/O in the timed region. Stock uses native dynamic scheduling; Eager/Lazy use their stated fixed paths, so final prime sets are not asserted equal. The CSV records compute-only aggregation, joint evaluation, and their sum.
