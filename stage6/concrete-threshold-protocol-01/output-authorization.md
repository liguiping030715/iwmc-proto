# Output authorization

Every decrypt request must bind: session identifier; image/class set; ordered
institution list; public weights; coverage/consensus thresholds; D5 coefficient
hash; fixed schedule hash; final ciphertext serialization hash; threshold
committee and receiver set. Key holders decrypt only after threshold approval
of this statement and accepted input proof identifiers. This rejects arbitrary
intermediate ciphertexts and limits chosen-ciphertext exposure.

A first active-security prototype may use authenticated broadcast and 2f+1
signed approvals under security-with-abort. Independent public recomputation
can check server evaluation against committed inputs but adds a full evaluation
cost; it is an integrity prototype, not a succinct proof of correct execution.
