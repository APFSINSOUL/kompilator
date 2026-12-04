#ifndef SINT_ANAL_H
#define SINT_ANAL_H

#include "leleleanal.h"

class SintAnal {
    friend class SemAnal;
private:
    struct Uzel {
        string imya;
        Uzel* roditel;
        Uzel* pervyi = nullptr;
        Uzel* poslednii = nullptr;
        Uzel* sleduyushchii = nullptr;
        Uzel* vydelenRanee;
        Token leksema{};
    };

    struct Oshibka {};

    Leleanal& lexer;
    ostream& otchet;
    ostream& spisokTokenov;
    Token token;
    Token sleduyushchii;
    Uzel* vydelen = nullptr;
    Uzel* koren = nullptr;
    int kolvoOshibok = 0;

    Uzel* dobavit(Uzel* roditel, const string& imya) {
        Uzel* uzel = new Uzel{imya, roditel, nullptr, nullptr, nullptr, vydelen};
        vydelen = uzel;
        if (roditel) {
            if (roditel->poslednii)
                roditel->poslednii->sleduyushchii = uzel;
            else
                roditel->pervyi = uzel;
            roditel->poslednii = uzel;
        }
        return uzel;
    }

    Token prochitatToken() {
        Token prochitannyi = lexer.sleduiToken();
        spisokTokenov << prochitannyi.tekst << " (type " << prochitannyi.tip
                     << "), line " << prochitannyi.liniya << ", column "
                     << prochitannyi.poz << '\n';
        return prochitannyi;
    }

    void prodvinut() {
        token = sleduyushchii;
        if (token.tip != KONEZ_TOK)
            sleduyushchii = prochitatToken();
    }

    void soobshit(const char* ozhidaetsya) {
        ++kolvoOshibok;
        otchet << "Syntax error at line " << token.liniya << ", column "
               << token.poz << ": expected " << ozhidaetsya << ", got ";
        if (token.tip == KONEZ_TOK)
            otchet << "end of file";
        else
            otchet << "'" << token.tekst << "'";
        otchet << '\n';
    }

    void vzyat(Uzel* uzel, int tip, const char* ozhidaetsya) {
        if (token.tip != tip) {
            soobshit(ozhidaetsya);
            throw Oshibka{};
        }
        vzyatTekushchii(uzel);
    }

    void vzyatTekushchii(Uzel* uzel) {
        dobavit(uzel, "'" + token.tekst + "'")->leksema = token;
        prodvinut();
    }

    bool etoTip() const {
        return token.tip == INT_TYPE_TOK || token.tip == DOUBLE_TYPE_TOK;
    }

    bool nachaloPrisaivaniya() const {
        return token.tip == ID_TOK && sleduyushchii.tip == ASSIGN_TOK;
    }

    bool konecTela() const {
        return token.tip == RETURN_TOK || token.tip == RBRACE_TOK ||
               token.tip == KONEZ_TOK;
    }

    void vosstanovit() {
        while (!konecTela() && !etoTip() && !nachaloPrisaivaniya()) {
            bool tochkaSZapyatoi = token.tip == TOCHZAP_TOK;
            prodvinut();
            if (tochkaSZapyatoi)
                break;
        }
    }

    void imya(Uzel* uzel) {
        vzyat(dobavit(uzel, "Id"), ID_TOK, "an identifier");
    }

    void tip(Uzel* uzel) {
        vzyat(dobavit(uzel, "Type"), etoTip() ? token.tip : INT_TYPE_TOK,
              "'int' or 'double'");
    }

    void zagolovok(Uzel* uzel) {
        uzel = dobavit(uzel, "Begin");
        tip(uzel);
        imya(dobavit(uzel, "FunctionName"));
        vzyat(uzel, LPAREN_TOK, "'('");
        vzyat(uzel, RPAREN_TOK, "')'");
        vzyat(uzel, LBRACE_TOK, "'{'");
    }

    void obyavlenie(Uzel* uzel) {
        uzel = dobavit(uzel, "Descr");
        tip(uzel);
        Uzel* spisok = dobavit(uzel, "VarList");
        imya(spisok);
        while (token.tip == ZAPETAI_TOK) {
            vzyatTekushchii(spisok);
            spisok = dobavit(spisok, "VarList");
            imya(spisok);
        }
        vzyat(uzel, TOCHZAP_TOK, "';'");
    }

    void vyrazhenie(Uzel* uzel) {
        uzel = dobavit(uzel, "Expr");
        term(uzel);
        while (token.tip == PLUS_TOK || token.tip == MINUS_TOK) {
            vzyatTekushchii(uzel);
            uzel = dobavit(uzel, "Expr");
            term(uzel);
        }
    }

    void term(Uzel* uzel) {
        uzel = dobavit(uzel, "Term");
        prostoeVyrazhenie(uzel);
        while (token.tip == MUL_TOK || token.tip == DIV_TOK) {
            vzyatTekushchii(uzel);
            uzel = dobavit(uzel, "Term");
            prostoeVyrazhenie(uzel);
        }
    }

    void prostoeVyrazhenie(Uzel* uzel) {
        uzel = dobavit(uzel, "SimpleExpr");
        switch (token.tip) {
            case ID_TOK:
                imya(uzel);
                break;
            case INT_TOK:
            case DOUBLE_TOK:
                vzyatTekushchii(dobavit(uzel, "Const"));
                break;
            case LPAREN_TOK:
                vzyatTekushchii(uzel);
                vyrazhenie(uzel);
                vzyat(uzel, RPAREN_TOK, "')'");
                break;
            default:
                soobshit("an identifier, a number or '('");
                throw Oshibka{};
        }
    }

    void prisaivanie(Uzel* uzel) {
        uzel = dobavit(uzel, "Op");
        imya(uzel);
        vzyat(uzel, ASSIGN_TOK, "'='");
        vyrazhenie(uzel);
        vzyat(uzel, TOCHZAP_TOK, "';'");
    }

    void telo(Uzel* koren) {
        Uzel* obyavleniya = nullptr;
        Uzel* operatory = nullptr;
        while (!konecTela()) {
            if (etoTip() && !operatory) {
                obyavleniya = dobavit(obyavleniya ? obyavleniya : koren,
                                      "Descriptions");
                try {
                    obyavlenie(obyavleniya);
                } catch (const Oshibka&) {
                    vosstanovit();
                }
            } else if (token.tip == ID_TOK) {
                if (!obyavleniya && !operatory)
                    soobshit("at least one declaration before assignments");
                operatory = dobavit(operatory ? operatory : koren, "Operators");
                try {
                    prisaivanie(operatory);
                } catch (const Oshibka&) {
                    vosstanovit();
                }
            } else {
                soobshit(operatory ? "an assignment or 'return'"
                                  : "a declaration or an assignment");
                prodvinut();
                vosstanovit();
            }
        }
        if (!obyavleniya && !operatory)
            soobshit("at least one declaration");
        if (!operatory)
            soobshit("at least one assignment");
    }

    void konecFunktsii(Uzel* uzel) {
        uzel = dobavit(uzel, "End");
        try {
            vzyat(uzel, RETURN_TOK, "'return'");
            imya(uzel);
            vzyat(uzel, TOCHZAP_TOK, "';'");
        } catch (const Oshibka&) {
            while (token.tip != RBRACE_TOK && token.tip != KONEZ_TOK)
                prodvinut();
        }
        if (token.tip == RBRACE_TOK)
            vzyatTekushchii(uzel);
        else
            soobshit("'}'");
        if (token.tip != KONEZ_TOK)
            soobshit("end of file after the function");
        while (token.tip != KONEZ_TOK)
            prodvinut();
    }

    void pechatDereva(const Uzel* uzel) {
        size_t glubina = 0;
        while (uzel) {
            otchet << string(glubina * 2, ' ') << uzel->imya << '\n';
            if (uzel->pervyi) {
                uzel = uzel->pervyi;
                ++glubina;
                continue;
            }
            while (uzel->roditel && !uzel->sleduyushchii) {
                uzel = uzel->roditel;
                --glubina;
            }
            uzel = uzel->sleduyushchii;
        }
    }

public:
    SintAnal(Leleanal& lexer, ostream& otchet, ostream& spisokTokenov)
        : lexer(lexer), otchet(otchet), spisokTokenov(spisokTokenov) {}
    SintAnal(const SintAnal&) = delete;
    SintAnal& operator=(const SintAnal&) = delete;

    ~SintAnal() {
        while (vydelen) {
            Uzel* uzel = vydelen;
            vydelen = uzel->vydelenRanee;
            delete uzel;
        }
    }


    bool analiz() {
        sleduyushchii = prochitatToken();
        prodvinut();
        koren = dobavit(nullptr, "Function");
        otchet << "Syntax Errors:\n";
        try {
            zagolovok(koren);
        } catch (const Oshibka&) {
            while (!konecTela() && token.tip != LBRACE_TOK &&
                   !etoTip() && !nachaloPrisaivaniya())
                prodvinut();
            if (token.tip == LBRACE_TOK)
                prodvinut();
        }
        telo(koren);
        konecFunktsii(koren);
        if (!kolvoOshibok)
            otchet << "No errors\n";
        otchet << '\n' << (kolvoOshibok ? "Partial parse tree:\n" : "Parse tree:\n");
        pechatDereva(koren);
        return kolvoOshibok == 0;
    }
};

#endif
