# jvsio (host mode)

JVS bus library by Takashi Toyoshima, BSD 3-Clause (see `LICENSE`).
<https://github.com/toyoshim/jvsio>, branch `c`, commit
`fc9c6db89735f4624f410c0073f17658461bf899`. Only the files needed to read a
JVS I/O board are here; the main branch has since moved to another language.

Local changes, marked `[240p Test Suite]` in the code:

- `jvsio_common_impl.h`: a reply with a bad checksum is dropped instead of used.
- `jvsio_host.c`: the test switch is reported as released again, and a poll with
  no answer is sent up to three more times before the bus is reset.

The serial port side is `../../source/jvs.c`.
