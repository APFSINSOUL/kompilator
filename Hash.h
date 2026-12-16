#ifndef HASH_H
#define HASH_H
#include <iostream>
#include <string>
using namespace std;
struct HashEntry 
{
 

     string tekst;
     int tip;

     int indeks;
     bool ispolzovano;
};

class HashTablisa


{
private:
    HashEntry* tablisa;
    int razmer;

    int kolvo;
    
    int hesh(const string& str) const {
        unsigned int h = 0;
        for (unsigned char c : str)
            h = h * 31u + c;
        return static_cast<int>(h % static_cast<unsigned int>(razmer));
    }
    
public:
    HashTablisa(int sz = 100)
     {
        razmer = sz;
        kolvo = 0;
        tablisa = new HashEntry[razmer];
        for (int i = 0; i < razmer; i++)
         {

            tablisa[i].ispolzovano = false;
        }
    }
    
    ~HashTablisa()
    
    {

        delete[] tablisa;
    }
    
    int dobavit(const  string& tekst, int tip) 
    {
        int idx = hesh(tekst);
        int start = idx;
        
        while (tablisa[idx].ispolzovano) 
        {
            if (tablisa[idx].tekst == tekst)
             {
                return idx;


            }
            idx = (idx + 1) % razmer;
            if (idx == start) 
            {
                return -1;
            }
        }
        
        tablisa[idx].tekst = tekst;
        tablisa[idx].tip = tip;


        tablisa[idx].indeks = idx;
        tablisa[idx].ispolzovano = true;
        kolvo++;
        return idx;
    }
    
    void pechat(FILE* f)
     {
        fprintf(f, "Hash Tablisa:\n");
        
        fprintf(f, "Tip | Text | Index v Tablise\n");
        for (int i = 0; i < razmer; i++) 
        {
            if (tablisa[i].ispolzovano) 
            {
                fprintf(f, "%d | %s | %d\n", tablisa[i].tip, tablisa[i].tekst.c_str(), tablisa[i].indeks);
            }
        }
    }
};

#endif
