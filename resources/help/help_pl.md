# Color Profiles – Pomoc

## Do czego służy aplikacja

Aplikacja pokazuje, jak te same liczby RGB wyglądają w różnych profilach barw. Wczytany zapisany obraz
(PNG/JPG) jest wyświetlany dwa razy:

- **Lewy widok – "Original (no profile)":** surowe liczby RGB z pliku, wysłane na ekran bez zmian.
  Wbudowany profil ICC jest tu ignorowany.
- **Prawy widok – "Converted (source → target)":** piksele są interpretowane w **profilu źródłowym** i
  przeliczane do **profilu docelowego**. Uzyskane liczby też są pokazane surowo, dlatego np. profil
  Wide Gamut wygląda blado.

## Edytory profili

Każdy edytor ma listę presetów (sRGB, Adobe RGB, Apple RGB, CIE RGB, Wide Gamut), pole **Gamma**, punkt bieli
(lista iluminantów: A, B, C, D50, D55, D65, D75, 9300K, E, F2, F7, F11 + x, y) oraz współrzędne x, y primarów
Red, Green i Blue. Presety, iluminanty i wzory pochodzą z wykładu „Barwa w grafice komputerowej”.
Zmiana dowolnego pola przełącza preset na *Custom*. Każda zmiana od razu odświeża wykres i przekonwertowany obraz.

## Potok konwersji

Dla każdego piksela:

1. dekodowanie gammy: `linear = encoded^γ_src`
2. przejście do XYZ: `XYZ = M_src · RGB_linear`
3. adaptacja chromatyczna Bradforda `A` z bieli źródłowej do docelowej (pomijana, gdy białe są równe)
4. przejście do docelowego RGB: `RGB_linear = M_dst⁻¹ · A · XYZ`
5. kodowanie gammy: `encoded = linear^(1/γ_dst)`

Macierz `M` powstaje z primarów i bieli: kolumny to `S_r·XYZ_r, S_g·XYZ_g, S_b·XYZ_b`, gdzie
`[S_r S_g S_b]ᵀ = [XYZ_r XYZ_g XYZ_b]⁻¹ · XYZ_white`.

## Poza gamutem

Piksel jest poza gamutem docelowym, gdy dowolny kanał jego liniowego docelowego RGB jest mniejszy od 0 lub
większy od 1.

- **Highlight:** takie piksele są malowane kolorem znacznika (domyślnie magenta, zmiana przyciskiem koloru).
- **Approximate:** kolor jest obcinany do [0, 1] w przestrzeni liniowej, a następnie kodowany gammą.

Liczba i procent pikseli poza gamutem są widoczne w panelu i na pasku stanu.

## Wykres chromatyczności

Prawa kolumna pokazuje wykres chromatyczności CIE 1931 xy: krzywą widmową ("podkowę") z linią purpury,
trójkąty gamutu **źródłowego** i **docelowego** oraz ich punkty bieli. Wykres odświeża się na żywo po
zmianie dowolnego pola profilu.

## Wczytywanie i zapis

- **File → Open image…** wczytuje PNG/JPG. Jeśli plik ma wbudowany profil, pola profilu źródłowego są nim
  wstępnie wypełnione (można je edytować; lewy widok pozostaje surowy).
- **File → Save result…** zapisuje przekonwertowany (prawy) obraz. Opcja **Embed target profile on save**
  dołącza do pliku profil docelowy; wartości pikseli nigdy się przy tym nie zmieniają.

## Scenariusz demonstracyjny

1. Wczytaj obraz, zostaw źródło = sRGB, ustaw cel = Wide Gamut.
2. Zapisz wynik jako PNG.
3. Wczytaj zapisany plik. Bez profili (lewy widok) wygląda źle (blado).
4. Ustaw źródło = Wide Gamut i cel = sRGB. Prawy widok znów wygląda poprawnie.

## Skróty klawiszowe

| Skrót | Działanie |
|---|---|
| Ctrl+O | Otwórz obraz |
| Ctrl+S | Zapisz wynik |
| Ctrl+1 | Poza gamutem: Highlight |
| Ctrl+2 | Poza gamutem: Approximate |
| Ctrl+G | Przełącz tryb poza gamutem |
| F1 | Pomoc |
| Ctrl+Q | Zakończ |
