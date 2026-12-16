#ifndef LELEANAL_H
#define LELEANAL_H

#include <string>
#include <fstream>
#include "Hash.h"

using namespace std;

enum TokenType {
    KONEZ_TOK=0, 
    ID_TOK,
    INT_TOK,
    DOUBLE_TOK,
    RETURN_TOK = 6, // Preserve token numbers in the report.
    INT_TYPE_TOK,
    DOUBLE_TYPE_TOK,
    PLUS_TOK,
    MINUS_TOK,
    MUL_TOK,
    DIV_TOK,
    ASSIGN_TOK,
    LPAREN_TOK,
    RPAREN_TOK,
    LBRACE_TOK,
    RBRACE_TOK,
    TOCHZAP_TOK,
    ZAPETAI_TOK
};

struct Token {
    int tip;
    string tekst;
    int liniya;
    int poz;
    int indeksHasha;
};

class Leleanal {
private:
    ifstream fil;
    char krut = '\0';
    int liniya;
    int poz;
    HashTablisa* hashTablisa;
    string errors;

    void perepisk() {
        if(fil.get(krut)){
            if(krut=='\n'){
                liniya++;
                poz = 0;
            } 
            
            else {
                poz++;
            }
        } else {
            krut = '\0';
            ++poz;
        }
    }

    void propuskProbel() {
        while(fil && (krut==' '||krut=='\t'||krut=='\n'||krut=='\r')){
            perepisk();
        }
    }

    bool etoBukva(char c) {
        return(c>='a'&&c<='z')||(c>='A'&&c<='Z');
    }

    bool etoChislo(char c) {
        return c>='0'&&c<='9';
    }

    Token sozdaiToken(int tip,const string& tekst,int startLiniya,int startPoz) {
        Token t;
        t.tip=tip;
        t.tekst=tekst;
        t.liniya=startLiniya;
        t.poz=startPoz;
        t.indeksHasha=hashTablisa->dobavit(tekst,tip);
        if (t.indeksHasha==-1){
            errors += "Hash table overflow at line " + to_string(startLiniya) +
                ", column " + to_string(startPoz) + ": cannot store '" + tekst + "'\n";
        }
        return t;
    }

    Token chitaiId() {
        int startLiniya=liniya;
        int startPoz=poz;
        string tekst="";

        bool digits = false;
        bool invalid = false;
        while(etoBukva(krut)||etoChislo(krut)){
            if (etoChislo(krut))
                digits = true;
            else if (digits)
                invalid = true;
            tekst+=krut;
            perepisk();
        }

        if (invalid) {
            errors += "Invalid identifier at line " + to_string(startLiniya) +
                ", column " + to_string(startPoz) + ": '" + tekst +
                "' cannot contain letters after digits\n";
        }

        if(tekst=="return")return sozdaiToken(RETURN_TOK,tekst,startLiniya,startPoz);
        if(tekst=="int")return sozdaiToken(INT_TYPE_TOK,tekst,startLiniya,startPoz);

        if(tekst=="double")return sozdaiToken(DOUBLE_TYPE_TOK,tekst,startLiniya,startPoz);

        return sozdaiToken(ID_TOK,tekst,startLiniya,startPoz);
    }

    Token chitaiChislo() {
        int startLiniya = liniya;
        int startPoz = poz;
        string tekst;
        while (etoChislo(krut)) {
            tekst += krut;
            perepisk();
        }

        if (etoBukva(krut)) {
            do {
                tekst += krut;
                perepisk();
            } while (etoBukva(krut) || etoChislo(krut));

            errors += "Invalid identifier at line " + to_string(startLiniya) +
                ", column " + to_string(startPoz) + ": '" + tekst +
                "' must start with a letter\n";
            return sozdaiToken(ID_TOK, tekst, startLiniya, startPoz);
        }

        bool dvoichno = krut == '.' || krut == ',';
        const char* prichina = nullptr;
        if (dvoichno) {
            if (krut == ',')
                prichina = "use a decimal point instead of a comma";
            tekst += krut;
            perepisk();
            if (!etoChislo(krut) && !prichina)
                prichina = "expected a digit after the decimal point";
            while (etoChislo(krut)) {
                tekst += krut;
                perepisk();
            }
            if (etoBukva(krut)) {
                if (!prichina)
                    prichina = "letters are not allowed in a number";
                do {
                    tekst += krut;
                    perepisk();
                } while (etoBukva(krut) || etoChislo(krut));
            }
        }

        if (prichina) {
            errors += "Invalid number at line " + to_string(startLiniya) +
                ", column " + to_string(startPoz) + ": '" + tekst + "': " +
                prichina + '\n';
        }
        return sozdaiToken(dvoichno ? DOUBLE_TOK : INT_TOK, tekst, startLiniya, startPoz);
    }

public:
    Leleanal(const string& filname){
        fil.open(filname, ios::binary);
        hashTablisa=new HashTablisa();
        liniya=1;
        poz=0;
        perepisk();
    }

    ~Leleanal(){
        delete hashTablisa;
        fil.close();
    }

    Token sleduiToken(){
        while (true) {
            propuskProbel();

            if (!fil) return Token{KONEZ_TOK, "KONEZ", liniya, poz, -1};

            int startLiniya=liniya;
            int startPoz=poz;

            if(etoBukva(krut))return chitaiId();
        
            if(etoChislo(krut))return chitaiChislo();

            char c=krut;
            perepisk();

            switch(c){
                case'+':return sozdaiToken(PLUS_TOK,"+",startLiniya,startPoz);
                case'-':return sozdaiToken(MINUS_TOK,"-",startLiniya,startPoz);
                case'*':return sozdaiToken(MUL_TOK,"*",startLiniya,startPoz);
                case'/':return sozdaiToken(DIV_TOK,"/",startLiniya,startPoz);

                case'=':return sozdaiToken(ASSIGN_TOK,"=",startLiniya,startPoz);
                case'(':return sozdaiToken(LPAREN_TOK,"(",startLiniya,startPoz);
                case')':return sozdaiToken(RPAREN_TOK,")",startLiniya,startPoz);
                case'{':return sozdaiToken(LBRACE_TOK,"{",startLiniya,startPoz);

                case'}':return sozdaiToken(RBRACE_TOK,"}",startLiniya,startPoz);
                case';':return sozdaiToken(TOCHZAP_TOK,";",startLiniya,startPoz);
                case',':return sozdaiToken(ZAPETAI_TOK,",",startLiniya,startPoz);
                default:
                    errors += "Unexpected character at line " + to_string(startLiniya) +
                        ", column " + to_string(startPoz) + ": '" +
                        (c == '\0' ? string("\\0") : string(1, c)) + "'\n";
            }
        }
    }

    bool otkryt() const { return fil.is_open(); }
    bool estOshibki() const { return !errors.empty(); }

    bool pechatResul(const string& filname){
        FILE*f=fopen(filname.c_str(),"w");
        if(!f)return false;

        fprintf(f,"Lexical Errors:\n");
        if(errors.empty())fprintf(f,"No errors\n");
        
       else fprintf(f,"%s\n",errors.c_str());
       
        hashTablisa->pechat(f);
        bool zapisano = !ferror(f);
        return fclose(f) == 0 && zapisano;
    }
};

#endif
