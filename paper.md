# The fastest possible checkmates from all 960 Chess960 starting positions

**Vedbhatawadekar** · December 2026 · Draft, not peer reviewed

## Abstract

For every one of the 960 Chess960 (Fischer Random, Freestyle) starting positions we determine the smallest number of moves in which checkmate can occur when both sides cooperate, and list every game that achieves it. White can mate on move 2 from 8 positions. From 84 others, including the standard one, the fastest mate is by Black on move 2. From 807 it is by White on move 3, and from the remaining 61 by Black on move 3. So checkmate by move 3 is possible from every starting position. There are 128,006 such shortest games in total. The results come from an unpruned exhaustive search, confirmed by a second program of different design.

## 1. The question

In standard chess the fastest possible checkmate is the fool's mate, for example 1.f3 e5 2.g4 Qh4#. It needs help from the losing side. We ask for the same thing from every Chess960 start: what is the shortest legal sequence of moves ending in checkmate?

This is about what is *possible*, not what good play leads to. We count length in plies (one move by one player). Games that end by resignation or agreement are not considered, since those can happen at any time.

## 2. Results

| Fastest checkmate | Plies | Starting positions | Shortest games |
|---|---:|---:|---:|
| White's 2nd move | 3 | 8 | 16 |
| Black's 2nd move | 4 | 84 | 452 |
| White's 3rd move | 5 | 807 | 117,421 |
| Black's 3rd move | 6 | 61 | 10,117 |
| **Total** | | **960** | **128,006** |

Two games are different if their move sequences differ, even when they reach the same final position.

**White mates on move 2.** The eight positions are:

| Number | White's back rank | Example |
|---:|---|---|
| 24 | NBQNBRKR | 1.d3 g5 2.Qxg5# |
| 28 | NBQNRKBR | 1.d3 g6 2.Qh6# |
| 41 | NNQBBRKR | 1.d3 g5 2.Qxg5# |
| 45 | NNQBRKBR | 1.d3 g6 2.Qh6# |
| 920 | RBKRBQNN | 1.e3 b6 2.Qa6# |
| 921 | RKRBBQNN | 1.e3 b5 2.Qxb5# |
| 940 | RBKRNQBN | 1.e3 b6 2.Qa6# |
| 941 | RKRBNQBN | 1.e3 b5 2.Qxb5# |

**The slowest positions.** In these 61 positions no checkmate is possible before Black's third move:

6 QNBNRBKR, 10 QNNRBBKR, 101 QNBBRNKR, 106 QNRNBBKR, 124 NBQRNKBR, 126 NQRNKBBR, 128 BBNRQNKR, 129 BNRBQNKR, 133 NRBBQNKR, 142 NRQNKBBR, 164 NBBRNKQR, 172 NBRNKQBR, 227 BNRQKNRB, 231 NRBQKNRB, 239 NRQKNRBB, 273 BNRBKNRQ, 277 NRBBKNRQ, 279 NRBKNRQB, 393 QRNBBNKR, 394 QRNNBBKR, 417 BRNBQNKR, 421 RNBBQNKR, 453 RNBBNKQR, 482 BQRNKBNR, 490 QRNKBBNR, 491 QRNKBNRB, 515 BRNQKNRB, 519 RNBQKNRB, 527 RNQKNRBB, 528 BBRNKQNR, 530 BRNKQBNR, 531 BRNKQNRB, 561 BRNBKNRQ, 565 RNBBKNRQ, 567 RNBKNRQB, 578 BQRNKBRN, 586 QRNKBBRN, 587 QRNKBRNB, 590 QRNKRBBN, 624 BBRNKQRN, 626 BRNKQBRN, 627 BRNKQRNB, 698 RQKNBBNR, 730 RKNQBBNR, 731 RKNQBNRB, 757 RKBBNNRQ, 761 RKNBBNRQ, 796 RBQKNRBN, 798 RQKNRBBN, 820 RBBKNQRN, 826 RKNQBBRN, 827 RKNQBRNB, 831 RKNQRNBB, 836 RBBKNRQN, 844 RBKNRQBN, 846 RKNRQBBN, 847 RKNRQNBB, 853 RKBBNRNQ, 858 RKNRBBNQ, 949 RKBBRNNQ, 950 RKBRNBNQ

An example is number 519, RNBQKNRB: 1.Ne3 c6 2.Nc4 Qb6 3.f3 Qxg1#.

**Other observations**

- No position has a unique shortest game. The minimum is 2.
- The most shortest games belong to number 193, BQNBRKNR, with 1,171.
- Every mate on move 2 is given by a queen. Among the 117,421 five-ply games, the mating move is made by a knight in 91,470, a queen in 23,331 and a bishop in 2,620.
- A position and its left-right mirror image do not always agree, because Chess960 castling is not symmetric. This changes the fastest mate in 7 of the 480 mirror pairs.

## 3. Method and why the answers are exact

For each start, the search visits **every** legal move sequence of length 1, then 2, and so on. It stops at the first length where at least one sequence ends in checkmate, after listing all of them. Nothing is skipped: there is no evaluation function, pruning or position cache.

This gives both halves of the proof. The listed games show that mate is possible at that length. The completed searches at every smaller length show that it is not possible sooner. No draw rule affects games this short.

The largest single search, at 6 plies, covered more than 127 million sequences for one start.

## 4. Verification

The listed games can be checked by anyone. The claim that nothing shorter exists depends on the software, so it was tested in several ways:

1. **Move rules.** The move generator reproduces published move counts to depth 5 for 960 Chess960 test positions, 17,031,106,591 sequences in all [1].
2. **Second program.** A separate program, with a different board representation and move generator, walks over distinct positions and counts the routes to each. It gives the same length and the same number of games for all 960 starts.
3. **Replay.** All 128,006 games were replayed with the python-chess library [2]. Each is legal, ends in checkmate, and is listed once.
4. **Symmetry.** Reflecting the board maps the castling-free shortest games of each start exactly onto those of its mirror image. Where the lengths differ, every faster game uses castling.
5. **Earlier results.** For the standard position we recover its 8 known fool's mates [3]. We also find 92 positions where Black can mate on move 2, matching the published solution to an IBM puzzle [4]. These are the 84 above plus the 8 where White can mate even sooner.

Both search programs were written by the same author, so they are not fully independent. An outside reimplementation would be welcome.

## 5. Relation to earlier work

The 92 positions allowing a mate by Black on move 2 were found in 2017 by solvers of IBM's *Ponder This* challenge [4], posed by Merse E. Gáspár. We are not aware of an earlier complete table for all 960 positions, or of an earlier list of all the shortest games. Our search for one was limited to the web, and we would be glad to hear of any.

## 6. Data and code

- `data/summary.csv`: one row per starting position, with the length, the mating side, the number of shortest games and an example.
- `data/all_games.csv.gz`: all 128,006 games.
- `reproduce.sh`: rebuilds and rechecks everything.

Positions use the standard Chess960 numbering, 0 to 959, where 518 is the standard setup.

## Acknowledgement of AI assistance

The programs, the computation and the draft of this text were produced with Claude (Anthropic) at the author's direction.

## References

1. A. Grant, *Ethereal* chess engine, Chess960 move-count test file `fischer.epd`. https://github.com/AndyGrant/Ethereal
2. *python-chess*. https://github.com/niklasf/python-chess
3. F. Labelle, *Statistics on chess games*. https://wismuth.com/chess/statistics-games.html
4. IBM Research, *Ponder This*, September 2017, "Fischer's Fool's Mate"; solution by T. Harley. https://research.ibm.com/blog/ponder-this-september-2017
