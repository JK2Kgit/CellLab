# CellLab

CellLab to edytor i symulator dwuwymiarowych automatów komórkowych. Możesz poeksperymentować z Game of Life, Wireworld i modelem pożaru albo stworzyć własny automat, wybierając stany komórek i reguły przejść w interfejsie.

## Budowanie i uruchamianie

Wymagania to CMake 3.28 lub nowszy, MSVC z modułem biblioteki standardowej C++23 i internet przy pierwszej konfiguracji. Zależności to SFML 3.0.2, Dear ImGui 1.91.5, ImGui-SFML 3.0, Boost.JSON 1.88 lub nowszy oraz GoogleTest 1.17.0 do testów. CMake pobiera potrzebne biblioteki.

Na Windows z Visual Studio 2022 zainstaluj pakiet „Programowanie aplikacji klasycznych w języku C++”. W PowerShellu przejdź do katalogu z tym README i wykonaj:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel
.\build\Release\celllab.exe
```

Na Windows ARM zamień `-A x64` na `-A ARM64` i zainstaluj narzędzia kompilacji ARM64 w Visual Studio. Użyj osobnego katalogu budowania przy zmianie architektury.

## Sterowanie

Przycisk **Help** w prawym górnym rogu otwiera instrukcję obsługi i listę zależności.

- **Preset** wczytuje przykładową planszę 80 × 56 wraz ze stanami i regułami.
- **States** pozwala dodawać stany i edytować ich nazwy oraz kolory. Na planszy lewy przycisk myszy zmienia stan, a prawy przywraca stan 0.
- **Rules** pozwala ustawić reguły przejścia. **Up** i **Down** zmieniają ich kolejność. Wygrywa pierwsza pasująca reguła.
- **Run/Pause** uruchamia i zatrzymuje symulację. **Step** wykonuje jedną generację, **Steps/s** ustawia tempo, a **Step time** pokazuje czas obliczenia ostatniego kroku. **Clear board** przywraca stan 0 na całej planszy.
- **Configuration** zapisuje i wczytuje automat w JSON za pomocą **Save** i **Load**. Domyślna nazwa pliku to `celllab.json`.

## Testy jednostkowe

Po zbudowaniu projektu uruchom:

```powershell
ctest --test-dir build -C Release --output-on-failure
```

CTest wyświetla osobny wynik dla każdego przypadku GoogleTest. Aby uruchomić tylko jeden przypadek, użyj filtra `-R`:

```powershell
ctest --test-dir build -C Release -R Simulation.GameOfLifeUsesPreviousGeneration --output-on-failure
```

## Wykorzystanie AI

AI wykorzystano przy planowaniu, tworzeniu interfejsu i debugowaniu.
