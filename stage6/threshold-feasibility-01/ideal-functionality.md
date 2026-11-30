# Ideal functionality

F_IWMC-OUT receives an already accepted client submission set, public weights,
and one final evaluated ciphertext. It releases only the agreed packed joint
decision vector to an authorized receiver set. It releases neither L, V, x, y,
coverage, consensus subdecisions, any share, nor a partial-decryption value.

This study assumes ten registered key holders for numerical examples but does
not freeze a threshold. A production instantiation must select (n,t), define
admission and output-recipient authorization, bind an epoch and ciphertext
identifier, and reject replay. A single output per authorized epoch is the
baseline; repeated decryption requires a composable proof or re-encryption.
