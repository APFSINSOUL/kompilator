#include <fstream>
#include <iostream>
#include <sstream>
#include "SemAnal.h"

int main() {
    Leleanal lexer("input.txt");
    if (!lexer.otkryt()) {
        std::ofstream output("output.txt");
        output << "Input error: cannot open input.txt\n";
        std::cerr << "Cannot open input.txt\n";
        return 1;
    }

    std::ostringstream sintaksis;
    std::ostringstream tokeny;
    SintAnal parser(lexer, sintaksis, tokeny);
    bool sintaksisVeren = parser.analiz();

    if (!lexer.pechatResul("output.txt")) {
        std::cerr << "Cannot write output.txt\n";
        return 1;
    }

    std::ofstream output("output.txt", std::ios::app);
    output << "\nTokens:\n" << tokeny.str() << '\n' << sintaksis.str() << '\n';
    bool uspeh = sintaksisVeren && !lexer.estOshibki();
    if (uspeh) {
        SemAnal semantika(output);
        uspeh = semantika.analiz(parser);
    } else {
        output << "Semantic analysis skipped because of lexical or syntax errors.\n";
    }

    output.close();
    if (!output) {
        std::cerr << "Cannot write the full report to output.txt\n";
        return 1;
    }
    std::cout << (uspeh ? "Analysis completed. See output.txt.\n"
                                 : "Analysis found errors. See output.txt.\n");
    return uspeh ? 0 : 1;
}
