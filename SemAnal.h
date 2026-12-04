#ifndef SEM_ANAL_H
#define SEM_ANAL_H

#include <sstream>
#include "SintAnal.h"

class SemAnal {
private:
    using Uzel = SintAnal::Uzel;

    struct Peremennaya {
        string imya;
        int tip;
        Peremennaya* sleduyushchaya;
    };

    Peremennaya* peremennye = nullptr;
    ostream& otchet;
    std::ostringstream postfiks;
    int kolvoOshibok = 0;

    static const char* imyaTipa(int tip) {
        return tip == INT_TYPE_TOK ? "int" : "double";
    }

    void oshibka(const Token& token, const string& opisanie) {
        ++kolvoOshibok;
        otchet << "Semantic error at line " << token.liniya << ", column "
               << token.poz << ": " << opisanie << '\n';
    }

    int naidiTip(const string& imya) const {
        for (auto* zapis = peremennye; zapis; zapis = zapis->sleduyushchaya) {
            if (zapis->imya == imya)
                return zapis->tip;
        }
        return 0;
    }

    int tipPeremennoi(const Token& imya) {
        int tip = naidiTip(imya.tekst);
        if (!tip)
            oshibka(imya, "undeclared variable '" + imya.tekst + "'");
        return tip;
    }

    void obyavleniya(const Uzel* spisok) {
        for (; spisok; spisok = spisok->pervyi->sleduyushchii) {
            const Uzel* tip = spisok->pervyi->pervyi;
            const Token& tipToken = tip->pervyi->leksema;
            for (const Uzel* imena = tip->sleduyushchii; imena;) {
                const Uzel* id = imena->pervyi;
                const Token& imya = id->pervyi->leksema;
                if (naidiTip(imya.tekst))
                    oshibka(imya, "duplicate declaration of '" + imya.tekst + "'");
                else
                    peremennye = new Peremennaya{imya.tekst, tipToken.tip, peremennye};
                postfiks << imya.tekst << ' ' << tipToken.tekst << '\n';

                const Uzel* zapyataya = id->sleduyushchii;
                imena = zapyataya ? zapyataya->sleduyushchii : nullptr;
            }
        }
    }

    int vyrazhenie(const Uzel* uzel) {
        const Uzel* pervyi = uzel->pervyi;
        if (uzel->imya == "SimpleExpr") {
            if (pervyi->leksema.tip == LPAREN_TOK)
                return vyrazhenie(pervyi->sleduyushchii);
            const Token& operand = pervyi->pervyi->leksema;
            postfiks << operand.tekst << ' ';
            if (operand.tip == ID_TOK)
                return tipPeremennoi(operand);
            return operand.tip == INT_TOK ? INT_TYPE_TOK : DOUBLE_TYPE_TOK;
        }

        int levyiTip = vyrazhenie(pervyi);
        const Uzel* znak = pervyi->sleduyushchii;
        if (!znak)
            return levyiTip;

        int pravyiTip = vyrazhenie(znak->sleduyushchii);
        postfiks << znak->leksema.tekst << ' ';
        if (!levyiTip || !pravyiTip)
            return 0;
        if (levyiTip != pravyiTip) {
            oshibka(znak->leksema, "operator '" + znak->leksema.tekst +
                    "' cannot combine " + imyaTipa(levyiTip) + " and " +
                    imyaTipa(pravyiTip));
            return 0;
        }
        return levyiTip;
    }

    void prisaivaniya(const Uzel* spisok) {
        for (; spisok; spisok = spisok->pervyi->sleduyushchii) {
            const Uzel* id = spisok->pervyi->pervyi;
            const Uzel* ravenstvo = id->sleduyushchii;
            const Token& imya = id->pervyi->leksema;
            postfiks << imya.tekst << ' ';
            int tipSleva = tipPeremennoi(imya);
            int tipSprava = vyrazhenie(ravenstvo->sleduyushchii);
            if (tipSleva && tipSprava && tipSleva != tipSprava)
                oshibka(ravenstvo->leksema, "cannot assign " +
                        string(imyaTipa(tipSprava)) + " to '" + imya.tekst +
                        "' of type " + imyaTipa(tipSleva));
            postfiks << "=\n";
        }
    }

public:
    explicit SemAnal(ostream& otchet) : otchet(otchet) {}
    SemAnal(const SemAnal&) = delete;
    SemAnal& operator=(const SemAnal&) = delete;

    ~SemAnal() {
        while (peremennye) {
            Peremennaya* zapis = peremennye;
            peremennye = zapis->sleduyushchaya;
            delete zapis;
        }
    }

    bool analiz(const SintAnal& parser) {
        otchet << "Semantic Errors:\n";
        const Uzel* zagolovok = parser.koren->pervyi;
        const Uzel* tip = zagolovok->pervyi;
        const Token& tipFunktsii = tip->pervyi->leksema;
        const Token& imyaFunktsii = tip->sleduyushchii->pervyi->pervyi->leksema;
        postfiks << imyaFunktsii.tekst << ' ' << tipFunktsii.tekst << '\n';

        const Uzel* spisokObyavlenii = zagolovok->sleduyushchii;
        const Uzel* spisokOperatorov = spisokObyavlenii->sleduyushchii;
        obyavleniya(spisokObyavlenii);
        prisaivaniya(spisokOperatorov);

        const Uzel* konec = spisokOperatorov->sleduyushchii;
        const Token& vozvrat = konec->pervyi->sleduyushchii->pervyi->leksema;
        int tipVozvrata = tipPeremennoi(vozvrat);
        if (tipVozvrata && tipVozvrata != tipFunktsii.tip)
            oshibka(vozvrat, "return type must be " + tipFunktsii.tekst +
                    ", got " + imyaTipa(tipVozvrata));
        postfiks << vozvrat.tekst << " return\n";

        if (!kolvoOshibok)
            otchet << "No errors\n";
        otchet << "\nPostfix notation:\n" << postfiks.str();
        return kolvoOshibok == 0;
    }
};

#endif
