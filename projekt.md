# CellLab — symulator automatów komórkowych

## Opis
Aplikacja w C++ do tworzenia i symulowania dwuwymiarowych automatów komórkowych. Użytkownik sam definiuje stany komórek oraz reguły przejść, bez konieczności pisania kodu.

## Główne funkcjonalności
- Interaktywna plansza 80 × 56 z rysowaniem komórek, startem, pauzą, regulacją prędkości i pomiarem czasu obliczenia kroku.
- Edytor stanów: nazwy i kolory dowolnej liczby stanów.
- Edytor reguł: przejścia między stanami zależne od liczby sąsiadów w wybranym stanie lub bezwarunkowe.
- Priorytety reguł: pierwsza pasująca reguła wygrywa; w przeciwnym razie stan się nie zmienia.
- Po pięć gotowych przykładów Game of Life, Wireworld i rozprzestrzeniania pożaru, w tym większa demonstracja w każdej grupie.
- Pięć losowo obsadzonych lasów o gęstości od 39% do 43%, które pokazują przejście w pobliżu progu perkolacji.
- Zapis i odczyt stanów, reguł i układu planszy w JSON za pomocą Boost.JSON.
- Testy jednostkowe silnika i odczytu konfiguracji.

## Planowane rozszerzenia
Złożone warunki AND/OR, wybór rodzaju sąsiedztwa i statystyki symulacji.

## Rozważane
Akceleracja GPU, 3d symulacja.

## Technologie
C++23, SFML, Dear ImGui, ImGui-SFML, Boost.JSON, GoogleTest i CMake. Instrukcja uruchomienia znajduje się w README.md.

## Zagadnienia C++

- Moduł `celllab.simulation` udostępnia silnik edytorowi i testom. Moduł `celllab.editor` udostępnia edytor aplikacji, a `import std` zapewnia dostęp do biblioteki standardowej.
- `std::expected` zgłasza błędy odczytu, walidacji i zapisu konfiguracji.
- `std::variant` przechowuje typ warunku, a `std::visit` oblicza, czy reguła pasuje.
- `constexpr` definiuje przesunięcia sąsiadów i pozwala sprawdzić indeks ostatniej komórki przez `static_assert`.

## Przykłady i źródła

- **Game of Life** obejmuje **Glider and blinker**, **Beehive**, **Lightweight spaceship**, **Pulsar** i **Gosper glider gun**. Większy wzór Gospera wypuszcza nowy glider co 30 generacji. [Artykuł Martina Gardnera](https://web.stanford.edu/class/sts145/Library/life.pdf) · [Przykłady w raporcie STFC](https://epubs.stfc.ac.uk/manifestation/8571/RAL-TR-2012-018.pdf) · [Wzór Gospera](https://conwaylife.com/wiki/Gosper_glider_gun)
- **Wireworld** obejmuje **Loop clock**, **AND truth table**, **XOR truth table**, **Clocked OR** i **Clock and splitter**. W przykładach AND i XOR cztery tory od góry odpowiadają wejściom `00`, `01`, `10` i `11`. W **Clocked OR** dwa zegary z diodami zasilają wspólne wyjście, które otrzymuje impuls co 20 generacji. [Gladkikh i Nigay, rysunki 18 i 20](https://doi.org/10.25088/ComplexSystems.27.1.19) · [Przykłady diod i bramki OR](https://demonstrations.wolfram.com/WireWorldGatesAndGadgets/)
- **Wildfire** obejmuje **Mixed forest**, **Dense forest**, **Intact firebreak**, **Firebreak with a gap** i **Patchwork forest**. Plansze pokazują wpływ gęstości drzew, przerw i korytarzy w uproszczonym modelu CellLab z ośmioma sąsiadami. W większym przykładzie ogień przechodzi przez połączone obszary, a odizolowany fragment lasu pozostaje zielony. [Model Fire Uriego Wilensky'ego](https://ccl.northwestern.edu/netlogo/models/Fire) · [Badanie pasów przeciwpożarowych w modelu automatu komórkowego](https://arxiv.org/abs/1509.04065)

### Wildfire density sweep

Pięć losowo obsadzonych plansz korzysta z tej samej kolejności losowania pól. Każdy kolejny wariant dodaje drzewa bez przesuwania poprzednich. Ogień zaczyna się od drzew przy lewej krawędzi. Gęstości dobrano w pobliżu progu perkolacji wynoszącego około 40,7% na nieskończonej siatce z ośmioma sąsiadami. Wyniki poniżej dotyczą konkretnego układu i planszy 80 × 56. [Badanie Malarza i Galama](https://arxiv.org/abs/cond-mat/0408338)

| Gęstość drzew | Spalone drzewa | Pierwsze dotarcie do prawej krawędzi |
| --- | --- | --- |
| 39% | 6,9% | — |
| 40% | 18,7% | — |
| 41% | 80,9% | 101. generacja |
| 42% | 83,6% | 97. generacja |
| 43% | 92,1% | 95. generacja |
