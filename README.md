# Fastest possible checkmates in Chess960

The shortest possible checkmate from each of the 960 Chess960 starting positions, with every game that achieves it.

| Fastest checkmate | Starting positions | Shortest games |
|---|---:|---:|
| White's 2nd move | 8 | 16 |
| Black's 2nd move | 84 | 452 |
| White's 3rd move | 807 | 117,421 |
| Black's 3rd move | 61 | 10,117 |

These are cooperative mates, like the fool's mate: they show what is possible, not what good play leads to.

- [paper.md](paper.md): results, method and checks
- [data/summary.csv](data/summary.csv): one row per starting position
- `data/all_games.csv.gz`: all 128,006 games
- `src/mates.cpp`: the exhaustive search
- `src/check2.cpp`: the second program used to confirm it

## Check it yourself

Install the Python package `chess`, then run:

```bash
./reproduce.sh
```

It rebuilds everything from scratch, downloads one public test file, and compares the results with the published data. Allow several minutes.

## Author and licence

By Vedbhatawadekar, 2026. Produced with Claude (Anthropic) at the author's direction. Not peer reviewed.

- Code (`src/`, `reproduce.sh`): [MIT](LICENSE)
- Paper and data (`paper.md`, `data/`, `tests/`): [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)
