#include <boost/process.hpp>

#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace bp = boost::process;

class UciEngine {
private:
    bp::opstream engine_input;
    bp::ipstream engine_output;
    bp::child engine;

    static bp::filesystem::path findEngine(const std::string& engine_path) {
        bp::filesystem::path requested(engine_path);
        if (requested.has_parent_path() && bp::filesystem::exists(requested)) {
            return requested;
        }

        bp::filesystem::path path = bp::search_path(engine_path);
        if (!path.empty()) {
            return path;
        }

        if (engine_path == "stockfish") {
            const std::vector<bp::filesystem::path> common_paths = {
                "/usr/games/stockfish",
                "/usr/local/bin/stockfish",
                "/opt/homebrew/bin/stockfish",
            };

            for (const auto& common_path : common_paths) {
                if (bp::filesystem::exists(common_path)) {
                    return common_path;
                }
            }
        }

        throw std::runtime_error("cannot find engine executable: " + engine_path);
    }

    std::string readLine() {
        std::string line;
        if (!std::getline(engine_output, line)) {
            throw std::runtime_error("engine output closed");
        }
        return line;
    }

public:
    explicit UciEngine(const std::string& engine_path)
        : engine(
              findEngine(engine_path),
              bp::std_in < engine_input,
              bp::std_out > engine_output) {}

    ~UciEngine() {
        if (engine.running()) {
            engine_input << "quit" << std::endl;
            engine.wait();
        }
    }

    void send(const std::string& command) {
        engine_input << command << std::endl;
        if (!engine_input) {
            throw std::runtime_error("failed to write command to engine");
        }
    }

    void waitFor(const std::string& expected) {
        while (true) {
            std::string line = readLine();
            if (line == expected) {
                return;
            }
        }
    }

    void initialize() {
        send("uci");
        waitFor("uciok");

        send("isready");
        waitFor("readyok");
    }

    std::string bestMoveFromFen(const std::string& fen, int depth) {
        send("ucinewgame");
        send("position fen " + fen);
        send("go depth " + std::to_string(depth));

        while (true) {
            std::string line = readLine();
            const std::string prefix = "bestmove ";

            if (line.rfind(prefix, 0) == 0) {
                size_t start = prefix.size();
                size_t end = line.find(' ', start);
                return line.substr(start, end - start);
            }
        }
    }
};

int main(int argc, char* argv[]) {
    const std::string stockfish_path = argc >= 2 ? argv[1] : "stockfish";
    const std::string start_position =
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

    try {
        UciEngine stockfish(stockfish_path);
        stockfish.initialize();

        std::string best_move = stockfish.bestMoveFromFen(start_position, 12);
        std::cout << "Best move: " << best_move << '\n';
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
        std::cerr << "Boost.Process and Stockfish are required. Install "
                     "Stockfish or set stockfish_path to the executable path.\n";
        return 1;
    }

    return 0;
}
