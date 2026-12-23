import chess
for n in range(960): print(n, chess.Board.from_chess960_pos(n).shredder_fen())
