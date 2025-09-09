# OS Challenge - Brute Force Brigade

This is the final `README.md` file.\
Place any internal notes in `Internal-README.md`.

> "In the README.md file, you will briefly present your
> experiments and the final solution. Also, describe the folder structure and branch structure, making sure that
> it is clear where the reader can find what. For the final report convert the README.md into a pdf file and submit it
> on DTU Learn."

## Project Structure

```
os-challenge-bruteforcebrigade/
│
├── Makefile            # builds server at repo root
├── server.c            # main entry point
├── messages.h          # from os-challenge-common
│
├── src/                # implementation files
│   ├── ...
│   ├── ...
│   └── ...
│
├── include/            # own headers
│   ├── [...].h
│   ├── [...].h
│   └── [...].h
│
├── experiments/        # each experiment has its own folder
│   ├── exp1_threads/
│   │   └── ...
│   └── exp2_epoll/
│       └── ...
│
├── scripts/            # convenience scripts
│   ├── run.sh
│   └── [...].sh
│
└── README.md           # the file you are reading now
```

## Building

To compile the code, run:

```bash
make
```

This will generate an executable named `server`, which you can run with:

```bash
./server <port>
```

## Experiments

TODO

### Experiment 1: _xxx_

<details>

<summary>Details</summary>

| Description  | Value      |
| ------------ | ---------- |
| Conducted by | name       |
| Date         | YYYY-MM-DD |

</details>

### Experiment 2: _xxx_

### ...
