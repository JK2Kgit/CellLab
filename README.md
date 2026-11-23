# CellLab

CellLab to edytor i symulator dwuwymiarowych automatów komórkowych. Możesz poeksperymentować z Game of Life, Wireworld i modelem pożaru albo stworzyć własny automat, wybierając stany komórek i reguły przejść w interfejsie.

## Budowanie i uruchamianie

Wymagania to CMake 3.24 lub nowszy, kompilator C++23 i dostęp do internetu przy pierwszej konfiguracji. CMake pobiera SFML 3.0.2, Dear ImGui 1.91.5 i ImGui-SFML 3.0. SFML obsługuje okno i renderowanie, Dear ImGui dostarcza kontrolki edytorów, a ImGui-SFML łączy obie biblioteki.

Na Windows z Visual Studio 2022 zainstaluj pakiet „Programowanie aplikacji klasycznych w języku C++”. W PowerShellu przejdź do katalogu z tym README i wykonaj:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel
.\build\Release\celllab.exe
```

Na Windows ARM zamień `-A x64` na `-A ARM64` i zainstaluj narzędzia kompilacji ARM64 w Visual Studio. Użyj osobnego katalogu budowania przy zmianie architektury.

Na Windows możesz też uruchomić `celllab.exe` dwuklikiem w Eksploratorze. Aplikacja otwiera własne okno, a rozmiar kontrolek dobiera przy starcie na podstawie skali ekranu.

## Sterowanie

1. Wybierz przykład w **Preset**. Wybór przykładu zastępuje bieżącą planszę, stany i reguły.
2. W **States** możesz dodać stan oraz zmienić jego nazwę i kolor. Lewy przycisk myszy przełącza komórkę na następny stan, a po ostatnim wraca do stanu 0. Prawy od razu przywraca stan 0. Przeciągnij, aby zmienić kilka komórek.
3. W **Rules** ustaw stan źródłowy i wynikowy. Zaznacz **Unconditional** albo wskaż stan sąsiada oraz zakres jego liczności. Przyciski **Up** i **Down** zmieniają priorytet.
4. **Run/Pause** włącza i zatrzymuje symulację, **Step** wykonuje jedną generację podczas pauzy, a **Steps/s** zmienia tempo. **Clear board** przywraca stan 0 na całej planszy, zachowując stany i reguły.

Plansza ma 60 × 40 pól. W każdej generacji komórki korzystają ze stanów z poprzedniej generacji. Reguła może uwzględnić maksymalnie ośmiu sąsiadów, a pola poza planszą są pomijane. Wygrywa pierwsza pasująca reguła. Gdy żadna nie pasuje, komórka zachowuje stan.

Na pokazie wybierz **Game of Life**, kliknij **Step** dwa razy i obserwuj trzy komórki pośrodku. Potem w **Rules** użyj **Up**, aby przesunąć bezwarunkową regułę `Alive → Empty` przed regułę przeżycia. Kolejny krok pokaże wpływ priorytetu na wynik.

## Plany rozwoju

- Zapis i odczyt konfiguracji automatów.
- Łączenie warunków reguł operatorami AND i OR oraz wybór rodzaju sąsiedztwa.
- Statystyki symulacji i testy jednostkowe.

## Wykorzystanie AI

Było wykorzytane przy planowaniu, tworzeniu ui i do debugowania błędów.
