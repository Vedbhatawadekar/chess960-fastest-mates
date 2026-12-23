"""Replay every game with python-chess and write the published data files.
Usage: build_data.py GAMES_DIR DATA_DIR"""
import chess, csv, collections, gzip, json, sys, os
from multiprocessing import Pool
G, D = sys.argv[1:3]
def one(n):
    start = chess.Board.from_chess960_pos(n); fen = start.shredder_fen(); rank = fen.split('/')[7].split()[0]
    out, seen, st = [], set(), collections.Counter()
    for line in open(f'{G}/{n}.txt'):
        b, san = start.copy(), []
        for u in line.split():
            assert not b.is_checkmate()
            m = chess.Move.from_uci(u); assert m in b.legal_moves, (n, line)
            san.append(b.san(m)); piece = b.piece_type_at(m.from_square); castle = b.is_castling(m); b.push(m)
        assert b.is_checkmate(), (n, line)
        assert line not in seen; seen.add(line)
        out.append(' '.join(san)); st['castling mate' if castle else chess.piece_name(piece)] += 1
        st['double check'] += len(b.checkers()) > 1; st['has castling'] += any(s.startswith('O') for s in san)
    plies = {len(x.split()) for x in out}; assert len(plies) == 1
    return n, rank, plies.pop(), sorted(out), st
if __name__ == '__main__':
    with Pool(8) as p: res = p.map(one, range(960), chunksize=4)
    tot = collections.defaultdict(collections.Counter)
    with open(f'{D}/summary.csv', 'w', newline='') as f, gzip.open(f'{D}/all_games.csv.gz', 'wt', newline='') as g:
        w, a = csv.writer(f), csv.writer(g)
        w.writerow(['sp_number', 'white_back_rank', 'plies', 'mating_side', 'mate_on_move', 'number_of_games', 'example']); a.writerow(['sp_number', 'white_back_rank', 'plies', 'game'])
        for n, r, k, games, st in res:
            w.writerow([n, r, k, 'White' if k % 2 else 'Black', (k + 1) // 2, len(games), games[0]])
            for x in games: a.writerow([n, r, k, x])
            tot[k] += st; tot[k]['starts'] += 1; tot[k]['games'] += len(games)
    print(json.dumps(tot, indent=1))
    by = {r: (k, len(g)) for _, r, k, g, _ in res}
    diff = [(r, by[r], by[r[::-1]]) for r in by if r < r[::-1] and by[r] != by[r[::-1]]]
    print('mirror pairs differing in length:', [d for d in diff if d[1][0] != d[2][0]], 'in count:', len(diff))
    for k in tot:
        z = [x for x in res if x[2] == k]; lo = min(len(x[3]) for x in z); hi = max(len(x[3]) for x in z)
        print(k, 'fewest', lo, [x[0] for x in z if len(x[3]) == lo][:8], 'most', hi, [x[0] for x in z if len(x[3]) == hi])
    print('SP518', [x[3] for x in res if x[0] == 518])
    print('6-ply starts', [(x[0], x[1]) for x in res if x[2] == 6]); print('unique', [(x[0], x[1], x[3]) for x in res if len(x[3]) == 1])
