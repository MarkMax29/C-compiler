# Compilator C / AtomC

Proiectul reprezintă implementarea unui compilator simplificat pentru un limbaj de tip C. Compilatorul parcurge toate etapele principale: analiză lexicală, analiză sintactică, analiză semantică, generare de cod și execuție pe o mașină virtuală proprie, bazată pe stivă.

Varianta finală nu verifică doar dacă programul este corect, ci generează instrucțiuni VM și pornește execuția din funcția `main`.

---

## Structura proiectului

```text
Compilator C/
├── main.c              # punctul de intrare al compilatorului
├── lexer.c / lexer.h   # analizor lexical
├── parser.c / parser.h # parser + semantică + generare de cod
├── ad.c / ad.h         # tabela de simboluri și domenii
├── at.c / at.h         # verificări și conversii de tipuri
├── gc.c / gc.h         # funcții pentru generarea codului VM
├── vm.c / vm.h         # mașina virtuală bazată pe stivă
├── utils.c / utils.h   # funcții auxiliare
└── tests/              # fișiere de test
```

---

## Fluxul compilatorului

Programul trece prin următoarele etape:

```text
fișier sursă .c
      ↓
loadFile()
      ↓
tokenize()
      ↓
parse()
      ↓
generare instrucțiuni VM
      ↓
CALL main
      ↓
run(entryCode)
```

În `main.c`, după parsare, se caută funcția `main` în tabela de simboluri:

```c
Symbol *symbolMain = findSymbolInDomain(symTable, "main");
```

Apoi se generează codul de intrare:

```c
Instr *entryCode = NULL;
addInstr(&entryCode, OP_CALL)->arg.instr = symbolMain->fn.instr;
addInstr(&entryCode, OP_HALT);
run(entryCode);
```

Astfel, VM-ul începe execuția printr-un `CALL main`, iar la final se oprește cu `HALT`.

---

## Analiza lexicală

Analizorul lexical, implementat în `lexer.c`, transformă codul sursă într-o listă de tokeni.

Sunt recunoscute:

- cuvinte cheie: `int`, `double`, `char`, `void`, `struct`, `if`, `else`, `while`, `return`;
- identificatori: variabile, funcții, parametri;
- constante: întregi, reale, caractere și stringuri;
- operatori: `+`, `-`, `*`, `/`, `<`, `=`, `==`, `!=`, `&&`, `||`;
- separatori: `(`, `)`, `{`, `}`, `[`, `]`, `;`, `,`.

Lista de tokeni poate fi afișată cu:

```c
showTokens(tokens);
```

---

## Tabela de simboluri și domeniile

Fișierele `ad.c` și `ad.h` gestionează simbolurile din program: variabile, parametri, funcții și structuri.

Tipurile de simboluri sunt:

| Tip simbol | Rol |
|---|---|
| `SK_VAR` | variabilă locală sau globală |
| `SK_PARAM` | parametru de funcție |
| `SK_FN` | funcție |
| `SK_STRUCT` | structură |

Proiectul folosește domenii/scope-uri pentru a separa simbolurile globale de cele locale. Funcțiile importante sunt:

| Funcție | Rol |
|---|---|
| `pushDomain()` | creează un domeniu nou |
| `dropDomain()` | elimină domeniul curent |
| `findSymbol()` | caută un simbol în domeniile active |
| `findSymbolInDomain()` | caută într-un domeniu exact |
| `addSymbolToDomain()` | adaugă un simbol |

Această parte este necesară pentru verificarea declarațiilor și pentru generarea corectă a codului pentru variabile locale, globale și parametri.

---

## Analiza de tipuri

Fișierele `at.c` și `at.h` verifică dacă expresiile sunt corecte semantic.

Funcții importante:

| Funcție | Rol |
|---|---|
| `canBeScalar()` | verifică dacă o expresie poate fi folosită ca valoare simplă |
| `convTo()` | verifică dacă un tip poate fi convertit în alt tip |
| `arithTypeTo()` | stabilește tipul rezultat pentru operații aritmetice |
| `cast()` | generează conversii necesare în cod |

Sunt tratate conversii între `int`, `double` și `char`, iar structurile și vectorii sunt verificați separat.

---

## Parserul

Parserul este implementat în `parser.c`. Acesta verifică regulile gramaticale ale limbajului și construiește logica programului.

În proiect, parserul a fost extins astfel încât să nu facă doar analiză sintactică, ci și:

- verificare semantică;
- adăugare de simboluri în tabela de simboluri;
- verificare de tipuri;
- generare de instrucțiuni pentru VM.

Au fost tratate construcții precum:

- declarații de variabile;
- declarații și apeluri de funcții;
- parametri;
- instrucțiuni `if`, `else`, `while`, `return`;
- expresii aritmetice și logice;
- atribuiri;
- constante și identificatori.

---

## Generarea de cod

Generarea de cod este realizată în principal prin `gc.c` și prin funcțiile din `parser.c`.

În această etapă, instrucțiunile din program sunt transformate în instrucțiuni VM.

Exemple de instrucțiuni generate:

| Instrucțiune | Rol |
|---|---|
| `PUSH.i` | pune un `int` pe stivă |
| `PUSH.f` | pune un `double` pe stivă |
| `PUSH.c` | pune un `char` pe stivă |
| `LOAD` | citește o valoare de la o adresă |
| `STORE` | scrie o valoare la o adresă |
| `FPADDR` | calculează adresa unei variabile locale/parametru |
| `CALL` | apelează o funcție |
| `RET` | revine din funcție |
| `ENTER` | pregătește cadrul funcției |
| `DROP` | elimină valori temporare de pe stivă |
| `HALT` | oprește execuția |

### Rolul instrucțiunii `DROP`

`DROP` este folosită pentru a elimina de pe stivă valorile care nu mai sunt necesare.

Exemplu: dacă o expresie este evaluată, dar rezultatul ei nu este folosit, valoarea rămasă pe stivă trebuie ștearsă pentru ca stiva să rămână corectă.

---

## Mașina virtuală

Mașina virtuală este implementată în `vm.c` și `vm.h`. Ea execută instrucțiunile generate de compilator.

VM-ul funcționează pe baza unei stive. Valorile sunt puse pe stivă, operațiile le consumă, iar rezultatele sunt puse înapoi pe stivă.

Au fost implementate instrucțiuni pentru:

- valori constante;
- operații aritmetice;
- comparații;
- atribuiri;
- apeluri de funcții;
- variabile locale și parametri;
- conversii de tip;
- controlul execuției: salturi, `if`, `while`, `return`.

Practic, VM-ul permite rularea efectivă a programelor compilate.

---

## Funcții externe

În proiect au fost adăugate și funcții externe utile pentru testare:

| Funcție | Rol |
|---|---|
| `put_i(int)` | afișează un număr întreg |
| `put_d(double)` | afișează un număr real |
| `put_c(char)` | afișează un caracter |
| `put_s(char*)` | afișează un string |
|get_i / get_d / get_c| citesc valori de la tastatură |

Aceste funcții permit testarea programelor fără a implementa complet biblioteca standard C.

---

## Exemple de funcționare

Un exemplu de program testat:

```c
int factorial(int n) {
    if (n <= 1) return 1;
    return n * factorial(n - 1);
}

void main() {
    put_i(factorial(4));
}
```

Compilatorul generează instrucțiuni VM pentru apelul funcției, transmiterea parametrilor, calcule și revenirea din funcție.

Pentru apeluri de funcții, ideea principală este:

```text
parametrii se pun pe stivă
CALL sare la funcție
ENTER pregătește cadrul local
RET revine la instrucțiunea următoare
```

---

## Cum se compilează și rulează

Compilare:

```bash
gcc *.c -o compilator
```

Rulare:

```bash
./compilator tests/testgc.c
```

Programul afișează tokenii, tabela de simboluri, instrucțiunile generate și rezultatul execuției pe VM.

---

## Ce am implementat în varianta finală

În varianta finală, proiectul a fost extins cu partea de generare de cod și execuție.

Pe scurt, au fost implementate:

- integrarea VM-ului în fluxul compilatorului;
- generarea instrucțiunilor pentru expresii;
- generarea codului pentru funcții;
- generarea codului pentru `if`, `while` și `return`;
- apelarea funcțiilor cu `CALL`;
- gestionarea cadrului de stivă cu `ENTER`, `FPADDR`, `RET`;
- operații cu `int`, `double` și `char`;
- conversii între tipuri;
- funcții externe de afișare/citire;
- pornirea execuției din `main`.

---

## Concluzie

Proiectul pornește de la analiza unui limbaj de tip C și ajunge până la execuția programului pe o mașină virtuală proprie. Astfel, sunt acoperite etapele principale ale unui compilator: tokenizare, parsare, analiză semantică, generare de cod și rulare.

Varianta finală demonstrează funcționarea unui compilator complet simplificat, capabil să proceseze programe C mici, să genereze instrucțiuni VM și să le execute corect.
