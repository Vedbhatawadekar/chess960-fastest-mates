"""Reflecting the board left-to-right must map castling-free shortest games of a start onto those of its mirror start.
Usage: mirror_check.py GAMES_DIR"""
import chess, sys
G = sys.argv[1]; flip = str.maketrans('abcdefgh', 'hgfedcba')
rank = {n: chess.Board.from_chess960_pos(n).board_fen()[-8:] for n in range(960)}; num = {r: n for n, r in rank.items()}
def load(n):
    free, castled, k = set(), 0, 0
    for l in open(f'{G}/{n}.txt'):
        b = chess.Board.from_chess960_pos(n); c = False; l = l.strip(); k = len(l.split())
        for u in l.split(): m = chess.Move.from_uci(u); c |= b.is_castling(m); b.push(m)
        if c: castled += 1
        else: free.add(l)
    return k, free, castled
d = {n: load(n) for n in range(960)}; same = diff = 0
for n in range(960):
    m = num[rank[n][::-1]]
    if n > m: continue
    (k, a, _), (j, b, _) = d[n], d[m]
    if k == j: assert {x.translate(flip) for x in a} == b, (n, m); same += 1
    else: assert not (a if k < j else b), (n, m); diff += 1   # the faster one must rely on castling
print(f'mirror check passed: {same} pairs match exactly, {diff} pairs differ in length only because of castling')
print('games containing castling:', sum(x[2] for x in d.values()))
