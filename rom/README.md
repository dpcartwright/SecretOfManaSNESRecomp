# rom/

Put your own cartridge image here. Nothing in this directory except this README
is ever committed.

| File | What | Size | SHA-256 |
|---|---|---|---|
| your image, e.g. `secretof-mana-usa.sfc` | *Secret of Mana (USA)* | 2,097,152 bytes, headerless | `4c15013131351e694e05f22e38bb1b3e4031dedac77ec75abecebe8520d82d5f` |

Its other digests: CRC32 `d0176b24`, SHA-1
`8133041a363e3cc68cedef40b49b6d20d03c505d`, MD5
`10a894199a9adc50ff88815fd9853e19`. The SHA-1 is the image the public
decompilation checks against.

The digests are of the bare image. This repository has no intake script: if
your copy has a 512-byte copier header (2,097,664 bytes), remove it first.
The file name must end in `.sfc` or `.smc`.

Then:

    cd port && tools/regen.sh --rom ../rom/secretof-mana-usa.sfc

which checks the CRC32 and SHA-256 (the values in `port/rom_identity.txt`)
before it generates anything. The Japanese release is a different image and is
refused.
