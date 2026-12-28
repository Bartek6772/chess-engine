#include "searcher.hpp"
#include "constants.hpp"
#include "evaluation.hpp"
#include "move.hpp"
#include "move_generator.hpp"
#include "pieces.hpp"
#include "static_exchange.hpp"
#include <algorithm>
#include <cstdint>
#include <iostream>
#include <ostream>
#include <syncstream>
#include <utility>

namespace {
constexpr int MATE = 30'000;
constexpr int INF = 100'000;
constexpr int STOP_INTERVAL = 1024;

constexpr int MATE_THRESHOLD = MATE - MaxEnginePLY;

int scoreToTT(int score, int ply) {
    if (score > MATE_THRESHOLD) return score + ply;
    if (score < -MATE_THRESHOLD) return score - ply;
    return score;
}

int scoreFromTT(int score, int ply) {
    if (score > MATE_THRESHOLD) return score - ply;
    if (score < -MATE_THRESHOLD) return score + ply;
    return score;
}

bool isCapture(Move move, const Board& board) {
    return board.squares[move.to()] != Pieces::None || move.type() == MoveType::EnPassant;
}

Move partialSort(int index, MoveList& moves) {
    int best_index = index;
    for (int j = index + 1; j < moves.size(); j++) {
        if (moves[j].score() > moves[best_index].score()) {
            best_index = j;
        }
    }
    std::swap(moves[best_index], moves[index]);
    return moves[index];
}
} // namespace

int Searcher::quiescence(int alpha, int beta, int ply, int reached_depth) {
    stats.quiescence_nodes++;
    stats.quienscence_depth = std::max(stats.quienscence_depth, ply);

    if (stats.quiescence_nodes % STOP_INTERVAL == 0 && shouldStop()) {
        stop_search = true;
    }

    if (stop_search) {
        return 0;
    }

    Piece::Color color = board.color_to_move;
    bool is_check = MoveGenerator::isCheck(board, color);

    if (!is_check) {
        int stand_pat = Evaluation::evaluateRelative(board);
        if (stand_pat >= beta) return beta;
        if (alpha < stand_pat) alpha = stand_pat;
    }

    MoveList moves;
    if (is_check) {
        // if (is_check && ply <= 2) {
        moves = MoveGenerator::generateMoves(board);
    } else {
        moves = MoveGenerator::generateCaptures(board);
    }

    scoreMoves(moves, Move(), MaxEnginePLY);

    bool has_legal_move = false;

    for (int i = 0; i < moves.size(); i++) {
        if (stop_search) return 0;
        Move move = partialSort(i, moves);

        if (!is_check && move.type() != MoveType::EnPassant) {
            // compensation for bishop - knight difference
            if (StaticExchange::SEE(move, board) < -50) continue;
        }

        board.makeMove(move);
        if (MoveGenerator::isCheck(board, color)) {
            board.unmakeMove();
            continue;
        }
        has_legal_move = true;
        int score = -quiescence(-beta, -alpha, ply + 1, reached_depth);
        board.unmakeMove();

        if (score >= beta) return beta;
        if (score > alpha) alpha = score;
    }

    if (is_check && !has_legal_move) {
        return -MATE + (ply + reached_depth);
    }

    return alpha;
}

template <Searcher::NodeType node_type>
int Searcher::negamax(int depth, int ply, int alpha, int beta) {
    stats.nodes++;

    if (stats.nodes % STOP_INTERVAL == 0 && shouldStop()) {
        stop_search = true;
    }

    if (stop_search) {
        return 0;
    }

    if (board.halfmove_clock >= 100 || (ply > 0 && board.isRepetition())) {
        return 0;
    }

    pv_table[ply].clear();
    int remaining_depth = depth - ply;
    Move tt_move = Move();

    const TTEntry* entry = table.get(board.hash);
    if (entry) {
        tt_move = entry->best_move;

        if constexpr (node_type != ROOT) {
            if (entry->depth >= remaining_depth) {
                int score = scoreFromTT(entry->score, ply);

                if (entry->flag == EXACT) {
                    pv_table[ply].push(entry->best_move);
                    return score;
                } else if (entry->flag == LOWER_BOUND) {
                    alpha = std::max(alpha, score);
                } else if (entry->flag == UPPER_BOUND) {
                    beta = std::min(beta, score);
                }

                if (alpha >= beta) return score;
            }
        }
    }

    if (ply >= depth) {
        return quiescence(alpha, beta, 0, ply);
    }

    Piece::Color color = board.color_to_move;

    if constexpr (node_type == NON_PV) {
        bool is_check = MoveGenerator::isCheck(board, board.color_to_move);
        int static_eval = Evaluation::evaluateRelative(board);

        // RFP
        if (!is_check && remaining_depth <= 3 && std::abs(beta) < MATE_THRESHOLD) {
            int margin = 120 * remaining_depth;

            if (static_eval >= beta + margin) {
                return beta;
            }
        }

        // Null Move
        bool notInZugzwang = [&]() {
            int knights = board.pieces(Piece::Knight, color).count();
            int bishops = board.pieces(Piece::Bishop, color).count();
            int rooks = board.pieces(Piece::Rook, color).count();
            int queens = board.pieces(Piece::Queen, color).count();
            int pieces = rooks + knights + bishops + queens;

            return pieces >= 2 || rooks > 0 || queens > 0;
        }();

        bool null_move_before = board.history[board.history_ptr - 1].move.isNull();

        if (!is_check && remaining_depth >= 3 && std::abs(beta) < MATE_THRESHOLD &&
            static_eval >= beta && !null_move_before && notInZugzwang) {

            int R = 2 + (remaining_depth / 6);

            board.makeNullMove();
            int eval = -negamax<NON_PV>(depth - R, ply + 1, -beta, -beta + 1);
            board.unmakeNullMove();

            if (eval >= beta) {
                return eval;
            }
        }
    }

    MoveList moves = MoveGenerator::generateMoves(board);
    scoreMoves(moves, tt_move, ply);

    int best_eval = -INF;
    int alpha_original = alpha;
    bool first_move = true;
    Move best_move;
    MoveList quiet_moves_tried;

    for (int i = 0; i < moves.size(); i++) {
        if (stop_search) return 0;
        Move move = partialSort(i, moves);

        board.makeMove(move);
        if (MoveGenerator::isCheck(board, color)) {
            board.unmakeMove();
            continue;
        }

        int eval = 0;
        if constexpr (node_type == ROOT || node_type == PV) {
            if (first_move) {
                eval = -negamax<PV>(depth, ply + 1, -beta, -alpha);
                first_move = false;
            } else {
                eval = -negamax<NON_PV>(depth, ply + 1, -alpha - 1, -alpha);

                if (eval > alpha && eval < beta) {
                    eval = -negamax<PV>(depth, ply + 1, -beta, -alpha);
                }
            }
        } else {
            eval = -negamax<NON_PV>(depth, ply + 1, -beta, -alpha);
        }

        board.unmakeMove();

        if (eval > best_eval) {
            best_eval = eval;
            best_move = move;

            if (eval > alpha) {
                alpha = eval;

                if constexpr (node_type != NON_PV) {
                    pv_table[ply].clear();
                    pv_table[ply].push(move);
                    pv_table[ply].insert(pv_table[ply + 1]);
                }
            }
        }

        if (eval >= beta) {
            if (!isCapture(move, board)) {
                killer_moves[ply][1] = killer_moves[ply][0];
                killer_moves[ply][0] = move;

                history_table.reward(remaining_depth, move, color);
                for (Move failed_move : quiet_moves_tried) {
                    history_table.penaltise(remaining_depth, failed_move, color);
                }

                if constexpr (node_type != ROOT) {
                    Move previous_move = board.history[board.history_ptr - 1].move;
                    counter_moves.update(previous_move, move);
                }
            }

            stats.beta_cutoffs++;
            break;
        }

        if (!isCapture(move, board)) {
            quiet_moves_tried.push(move);
        }
    }

    if (stop_search) {
        return 0; // prevents overwriting good TT entry
    }

    if (best_eval == -INF) {
        if (MoveGenerator::isCheck(board, color)) {
            return -MATE + ply;
        }
        return 0;
    }

    NodeFlag flag = EXACT;
    if (best_eval <= alpha_original) flag = UPPER_BOUND;
    else if (best_eval >= beta) flag = LOWER_BOUND;

    table.store({
        board.hash,
        static_cast<int16_t>(scoreToTT(best_eval, ply)),
        static_cast<uint8_t>(remaining_depth),
        flag,
        best_move,
    });

    return best_eval;
}

void Searcher::scoreMoves(MoveList& moves, Move pv_move, int ply) {

    auto mvv_lva = [&](const Move& move) -> int {
        int from = move.from();
        int to = move.to();

        int attacker_value = Evaluation::getPieceValue(board.squares[from]);
        int victim_value = 0;

        if (move.type() == MoveType::EnPassant) {
            victim_value = Evaluation::PawnValue;
        } else {
            victim_value = Evaluation::getPieceValue(board.squares[to]);
        }

        return victim_value - attacker_value / 10;
    };

    constexpr int PV_MOVE = 30'000;
    constexpr int QUEEN_PROMOTION = 29'000;
    constexpr int CAPTURE = 27'000; // [26'000, 28'000]
    constexpr int MINOR_PROMOTION = 24'000;
    constexpr int KILLER_1 = 23'000;
    constexpr int KILLER_2 = 22'000;
    constexpr int COUNTER_MOVE = 21'000;
    constexpr int QUIET = 10'000; // [0, 20'000]

    using MoveType::PromotionQueen;

    Move response;
    if (board.history_ptr > 0) {
        Move previous_move = board.history[board.history_ptr - 1].move;
        response = counter_moves.get(previous_move);
    }

    for (Move& move : moves) {
        int score = [&]() {
            // clang-format off
            if (move == pv_move)               return PV_MOVE;
            if (move.type() == PromotionQueen) return QUEEN_PROMOTION;
            if (isCapture(move, board))        return CAPTURE + mvv_lva(move);
            if (move == killer_moves[ply][0])  return KILLER_1;
            if (move == killer_moves[ply][1])  return KILLER_2;
            if (move == response)              return COUNTER_MOVE;
            if (move.isPromotion())            return MINOR_PROMOTION;
            return QUIET + history_table.get(move, board.color_to_move);
            // clang-format on
        }();

        move.setScore(score);
    }
}

SearchResult Searcher::findBestMove(int depth, int time) {
    depth = std::min(depth, MaxSearchDepth);
    start_point = std::chrono::steady_clock::now();
    stats = SearchStats();
    time_limit = time;
    PVLine best_pv;
    history_table.clear();

    MoveList initial_moves = MoveGenerator::generateLegalMoves(board);
    scoreMoves(initial_moves, Move(), 0);
    Move panic_move = partialSort(0, initial_moves);
    best_pv.push(panic_move);

    constexpr int DEFAULT_DELTA = 100;

    int best_score = 0;
    for (int current_depth = 1; current_depth <= depth; current_depth++) {

        int alpha = -INF;
        int beta = INF;
        int delta = DEFAULT_DELTA;

        if (current_depth >= 4 && std::abs(best_score) < MATE_THRESHOLD) {
            alpha = best_score - delta;
            beta = best_score + delta;
        }

        int score = 0;
        while (!stop_search) {
            if (alpha < -INF) alpha = -INF;
            if (beta > INF) beta = INF;

            uint64_t nodes_before = stats.quiescence_nodes;
            score = negamax<ROOT>(current_depth, 0, alpha, beta);
            stats.nodes += stats.quiescence_nodes - nodes_before;

            if (score <= alpha) {
                // beta = alpha;
                alpha = alpha - delta;
                delta *= 2;
            } else if (score >= beta) {
                // alpha = beta;
                beta = beta + delta;
                delta *= 2;
            } else {
                break;
            }
        }

        if (stop_search) break;
        delta = DEFAULT_DELTA;

        if (pv_table[0].count > 0) {
            best_pv = pv_table[0];
        }
        best_score = score;
        stats.depth = current_depth;

        long used = searchTime();
        int absolute_score = best_score * (board.whiteToMove() ? 1 : -1);
        reportInfo(current_depth, best_score, used);

        if (time_limit - used <= used * 4) {
            break;
        }

        history_table.age();
    }

    stats.time_ms = searchTime();
    if (stats.time_ms > 0) {
        unsigned long long nps = (stats.nodes * 1000) / stats.time_ms;
        stats.nodes_per_second = nps;
        stats.mln_nodes_per_second = nps / 1000000;
    }
    int absolute_score = best_score * (board.whiteToMove() ? 1 : -1);

    std::vector<Move> pv(best_pv.moves.begin(), best_pv.moves.begin() + best_pv.count);

    return {
        .best_move = pv.empty() ? panic_move : best_pv.moves[0],
        .pv = pv,
        .stats = stats,
        .score = absolute_score,
    };
}

void Searcher::stop() {
    stop_search = true;
}

void Searcher::enableInfo() {
    info = true;
}

void Searcher::reportInfo(int depth, int score, long time) {
    if (!info) return;

    unsigned long long nps = stats.nodes;
    if (time != 0) {
        nps = (stats.nodes * 1000) / time;
    }

    // clang-format off
    std::osyncstream(std::cout) << "info"
    << " depth " << depth 
    << " seldepth " << stats.quienscence_depth 
    << " time " << time
    << " score cp " << score
    << " nodes " << stats.nodes
    << " nps " << nps
    << " hashfull " << table.fillRate()<< std::endl;
    // clang-format on
}

long Searcher::searchTime() {
    using namespace std::chrono;
    auto now = steady_clock::now();
    auto elapsed = duration_cast<milliseconds>(now - start_point).count();
    return elapsed;
}

bool Searcher::shouldStop() {
    return searchTime() >= time_limit;
}