# NAL — Neural Artificial Life

An offline artificial-life laboratory for the original Game Boy, written in C with GBDK-2020. Organisms use inherited, mutable integer neural networks, not scripted navigation.

## Controls

- D-pad: move laboratory cursor
- A: add food at cursor
- B: toggle a hazard at cursor
- SELECT: cycle mutation rate (threshold out of 256)
- START: pause/resume

Organisms consume energy, eat food, reproduce and die. Their brains choose movement or rest. A population extinction restarts with random founders. No hardware modifications required.

## Build and install

Install [GBDK-2020](https://github.com/gbdk-2020/gbdk-2020/releases), then run `make GBDK=/path/to/gbdk`. On Windows use `C:\\gbdk\\bin\\lcc.exe -o NAL.gb src/main.c`.

GitHub Actions builds `NAL.gb` as a downloadable artifact on pushes. Open Actions, select a successful Build NAL ROM run, download NAL-ROM, extract it, and copy NAL.gb into your handheld's GB folder. Regenerate the stock firmware game index if needed.

## Status

Initial prototype: 24 organisms, fixed-point 8/8/5 neural network (117 parameters), mutation and environmental editing. Persistence, brain inspection and external sensors are future work. No hardware benchmark yet.
