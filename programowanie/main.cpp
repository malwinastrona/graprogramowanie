#include <raylib.h>
#include <vector>
#include <cstdlib>
#include <string>
#include <fstream>
#include <stdexcept>
#include <ctime>
using namespace std;

Color PUDROWY_ROZ = { 255, 182, 193, 255 };

void ZapiszWynik(int wynik) {
    ofstream plik("wyniki.txt", ios::app); //zapis do pliku
    if (!plik.is_open()) throw runtime_error("Blad: Nie mozna otworzyc pliku!"); //wyjatek
    plik << "Gracz zdobył: " << wynik << " pkt\n";
}

class BytGraficzny { //klasa, interfejs
public:
    virtual void Narysuj() = 0;  //metoda składowa
    virtual ~BytGraficzny() {}
};

class SpadajacaRzecz : public BytGraficzny { //klasa
protected:
    float pozX, pozY, predkosc, promien;
public:
    SpadajacaRzecz(float x, float y) /*konstruktor*/ : pozX(x), pozY(y), predkosc(4.5f), promien(15.0f) {} //lista inicjalizacyjna
    virtual ~SpadajacaRzecz() {} //wirtualny destruktor
    virtual void LeciWDol() { pozY += predkosc; } //funkcja wirtualna
    virtual int EfektZlapania() = 0; //klasa abstrakcyjna
    bool UciekloZaEkran() { return pozY > 650; }
    Vector2 Srodek() { return { pozX, pozY }; }
    float PromienKolizji() { return promien; }
};

class Bonus : public SpadajacaRzecz { //klasa, dziedziczenie
public:
    Bonus(float x, float y) : SpadajacaRzecz(x, y) {}
    void Narysuj() override { DrawCircle(pozX, pozY, promien, GREEN); }
    int EfektZlapania() override { return 15; } //polimorfizm
};

class Przeszkoda : public SpadajacaRzecz {
public:
    Przeszkoda(float x, float y) : SpadajacaRzecz(x, y) {}
    void Narysuj() override { DrawCircle(pozX, pozY, promien, RED); }
    int EfektZlapania() override { return -1; }
};

class StatekGracza {
public:
    class Staty { //klasa zagniezdzona
    public:
        int punkty = 0, zycia = 3;
    };
    Staty statystyki;
    static int MaxZycia() /* metoda statyczna */ { return 3; }

private:
    float pozX, pozY, szerokosc, wysokosc, predkoscStatku;

public:
    StatekGracza(float x, float y) : pozX(x), pozY(y), szerokosc(80), wysokosc(20), predkoscStatku(7.5f) {}
    void Narysuj() { DrawRectangle(pozX, pozY, szerokosc, wysokosc, RAYWHITE); }
    void Sterowanie() {
        if (IsKeyDown(KEY_LEFT) && pozX > 0) pozX -= predkoscStatku;
        if (IsKeyDown(KEY_RIGHT) && (pozX + szerokosc) < GetScreenWidth()) pozX += predkoscStatku;
    }
    Rectangle PobierzHitbox() { return { pozX, pozY, szerokosc, wysokosc }; }
    void ResetGry() { statystyki.punkty = 0; statystyki.zycia = MaxZycia(); pozX = 360; }
};

enum TrybGry { GRANIE, EKRAN_KONCOWY };

int main() {
    srand(time(NULL));
    InitWindow(800, 600, "MALWINA GRA");
    SetTargetFPS(60);

    StatekGracza player(360, 550);
    vector<SpadajacaRzecz*> rzeczy; //kolekcja

    int licznik = 0;
    float ostatniX = 400.0f;
    TrybGry tryb = GRANIE;
    int opcja = 0;
    bool zapisano = false;

    while (!WindowShouldClose()) {
        if (tryb == GRANIE) {
            player.Sterowanie();
            if (++licznik > 40) {
                float nowyX = ostatniX + (rand() % 301 - 150);
                if (nowyX < 20) nowyX = 20;
                if (nowyX > 770) nowyX = 770;
                ostatniX = nowyX;
                if (rand() % 2 == 0)
                    rzeczy.push_back(new Bonus(nowyX, -20));
                else
                    rzeczy.push_back(new Przeszkoda(nowyX, -20));
                licznik = 0;
            }
            for (int i = 0; i < (int)rzeczy.size(); i++) {
                rzeczy[i]->LeciWDol();
                if (CheckCollisionCircleRec(rzeczy[i]->Srodek(), rzeczy[i]->PromienKolizji(), player.PobierzHitbox())) {
                    int w = rzeczy[i]->EfektZlapania();
                    if (w > 0) player.statystyki.punkty += w;
                    else player.statystyki.zycia += w;
                    delete rzeczy[i]; 
                    rzeczy.erase(rzeczy.begin() + i); i--;
                    if (player.statystyki.zycia <= 0) { tryb = EKRAN_KONCOWY; zapisano = false; }
                    continue;
                }
                if (rzeczy[i]->UciekloZaEkran()) { delete rzeczy[i]; rzeczy.erase(rzeczy.begin() + i); i--; }
            }
        }
        else {
            if (!zapisano) {
                try { ZapiszWynik(player.statystyki.punkty); }
                catch (const exception& e) { TraceLog(LOG_ERROR, e.what()); } //obsluga wyjatku
                zapisano = true;
            }
            if (IsKeyPressed(KEY_UP)) opcja = 0;
            if (IsKeyPressed(KEY_DOWN)) opcja = 1;
            if (IsKeyPressed(KEY_ENTER)) {
                if (opcja == 0) {
                    player.ResetGry();
                    for (int i = 0; i < (int)rzeczy.size(); i++) delete rzeczy[i];
                    rzeczy.clear(); ostatniX = 400.0f; tryb = GRANIE;
                }
                else break;
            }
        }

        BeginDrawing();
        ClearBackground(BLACK);
        if (tryb == GRANIE) {
            player.Narysuj();
            for (int i = 0; i < (int)rzeczy.size(); i++) rzeczy[i]->Narysuj();
            DrawText(("PUNKTY: " + to_string(player.statystyki.punkty)).c_str(), 10, 10, 20, PUDROWY_ROZ);
            DrawText(("ZYCIA: " + to_string(player.statystyki.zycia)).c_str(), 10, 40, 20, PUDROWY_ROZ);
        }
        else {
            DrawText("KONIEC GRY", 280, 150, 40, PUDROWY_ROZ);
            DrawText(("Zdobylas: " + to_string(player.statystyki.punkty) + " pkt").c_str(), 310, 240, 20, RAYWHITE);
            DrawText("-> Zagraj ponownie", 300, 320, 20, opcja == 0 ? PUDROWY_ROZ : DARKGRAY);
            DrawText("-> Wyjdz", 300, 360, 20, opcja == 1 ? PUDROWY_ROZ : DARKGRAY);
        }
        EndDrawing();
    }

    for (int i = 0; i < (int)rzeczy.size(); i++) delete rzeczy[i];
    CloseWindow();
    return 0;
}