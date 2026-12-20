# Arkanoid (C++ / SFML)

Prosty Arkanoid z menu głównym, pauzą, zapisem/odczytem stanu gry oraz listą ostatnich wyników.

## Wymagania
- **Kompilator:** MinGW-w64 (GCC 14.2.0), standard **C++17**
- **Biblioteka:** **SFML 3.1.0**
- **Zasoby obok `.exe`:** pliki `.dll` z folderu `bin/` paczki SFML oraz czcionka `arial.ttf`

## Pliki w projekcie
- `main.cpp` – okno gry, klasa `Menu`, maszyna stanów, pętla główna, pauza/HUD i obsługa `wyniki.txt`
- `Game.h` – deklaracje klas (`Paletka`, `Pilka`, `Stone`, `GameState`, `Game`) i struktury `BlockData`
- `Game.cpp` – logika gry, kolizje, punktacja oraz zapis/odczyt stanu (`zapis.txt`)
- `run.bat` – skrypt do kompilacji programu (tworzy `sfml-app.exe`; ścieżki w skrypcie trzeba dostosować do własnego komputera)

## Sterowanie
- **Menu:** `↑` / `↓` – wybór, `Enter` – zatwierdź
- **Gra:** `A` / `D` lub `←` / `→` – ruch paletki
- `P` – pauza i zapis stanu w pamięci
- `F9` – cofnięcie do zapisu z pamięci (`P`)
- `F5` – zapis gry do pliku `zapis.txt`
- `ESC` – powrót do menu

## Uruchomienie
Wrzuć pliki `.dll` z SFML 3.1.0 i `arial.ttf` do folderu z projektem, a potem uruchom `run.bat`, który skompiluje program. Następnie uruchom `sfml-app.exe`, który startuje grę. Pliki `zapis.txt` i `wyniki.txt` generują się automatycznie podczas gry.