#include "benchmark/Benchmark.h"
#include "ui/Ui.h"
#include "../tests/Tests.h"
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string_view>

namespace {
    void PrintHelp(std::ostream& output) {
        output << "Использование:\n"
                  "  app [console]                       Консольное меню\n"
                  "  app tests                           C++-тесты\n"
                  "  app benchmark [quick|full] [CSV]    Замеры для AVL и хеш-таблицы\n";
    }

    void BenchmarkCommand(int argc, char** argv) {
        const std::string_view mode = argc > 2 ? std::string_view(argv[2]) : "full";
        if (argc > 4 || (mode != "quick" && mode != "full"))
            throw std::invalid_argument("Ожидалось benchmark [quick|full] [CSV]");
        const bool quick = mode == "quick";
        const char* path = argc == 4 ? argv[3] : (quick ? "build/results-quick.csv" : "results/results.csv");
        RunBenchmark(quick, path, std::cout);
    }
}

int main(int argc, char** argv) {
    try {
        const std::string_view mode = argc > 1 ? std::string_view(argv[1]) : "console";
        if (mode == "console" && argc <= 2) {
            const auto app = std::filesystem::weakly_canonical(argv[0]);
            RunConsole(std::cin, std::cout, app.parent_path().parent_path());
        } else if ((mode == "tests" || mode == "--test") && argc == 2) {
            return runTests(std::cout);
        } else if (mode == "benchmark" || mode == "--bench") {
            BenchmarkCommand(argc, argv);
        } else if (mode == "--help" && argc == 2) {
            PrintHelp(std::cout);
        } else {
            PrintHelp(std::cerr);
            return 2;
        }
        return 0;
    } catch (const std::invalid_argument& error) {
        std::cerr << "Ошибка: " << error.what() << '\n';
        return 2;
    } catch (const std::exception& error) {
        std::cerr << "Ошибка: " << error.what() << '\n';
        return 1;
    }
}
