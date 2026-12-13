# Mateo GFiltr Pro

Wtyczka VST3 (Windows, 64-bit): dynamiczny tłumik rezonansów. Na bieżąco wykrywa problematyczne rezonanse i automatycznie je redukuje, tylko tam i wtedy, gdy są potrzebne. Pobliskie pasma pozostają nietknięte, więc barwa źródła zostaje zachowana. Efekt to gładszy, bardziej zrównoważony dźwięk bez ręcznego wycinania częstotliwości.

Wygląd: logo M, drewniana obudowa, kolorowy interfejs 3D z łagodnymi, kolorowymi skalami i animowanym wykresem redukcji.

![Mateo GFiltr Pro](docs/screenshot.png)

## Co potrafi
- Usuwa szorstkość z dowolnego źródła dźwięku.
- Automatycznie śledzi rezonanse, które zmieniają częstotliwość.
- Czyści muł, dudnienie i efekt zbliżeniowy.
- Łagodzi piskliwe i przenikliwe sybilanty.
- Dzięki trybowi niskiej latencji (0 próbek) daje dopracowane brzmienie już podczas nagrywania.

## Funkcje

| Sekcja | Mateo GFiltr Pro |
|---|---|
| Sekcja główna | Tryb **łagodny** (adaptacyjny próg, reaguje na względne rezonanse, stabilny przy dynamicznym wokalu) i **twardy** (zależny od poziomu, agresywniejszy, do sound designu). Pokrętła **GŁĘBOKOŚĆ** (do ok. 40 dB wcięć), **SZCZEGÓŁY** (szerokość cięć), **ATAK** i **ZWOLNIENIE** (zależne od częstotliwości) |
| Stereo | **L/R** lub **M/S**, **LINK** 0–100% (od podwójnego mono do wspólnej analizy), **FOKUS** na L/M lub P/S |
| Pochylenie | Osobne ustawienia dla dołu (poniżej ok. 500 Hz) i góry (powyżej ok. 2 kHz) dla szczegółów, ataku i zwolnienia. Najechanie kursorem podświetla obszar na wykresie |
| Skala | **MAKS. CIĘCIE**, czyli limit redukcji (szary obszar na wykresie), oraz **WET TRIM** |
| Wykres redukcji | Animowany wykres redukcji w czasie rzeczywistym w kolorowej skali i widmo wejścia. Zakres −3 do −40 dB |
| Krzywa głębokości | Do **8 pasm** działających jak odwrotny EQ (EQ w torze detekcji). Kształty: obcięcie dołu, półka dolna, półka górna, obcięcie góry, dzwon, **pasmowy** (pasma działają równolegle), wycięcie, nachylenie. Każde pasmo ma częstotliwość, głębokość, Q lub nachylenie, fokus stereo, włącz/omiń oraz **odsłuch pasma** (delta pasma albo solo) |
| Węzły | Dwuklik tworzy pasmo (przy lewym i prawym końcu powstaje obcięcie; Ctrl+dwuklik daje pasmowe). Prawy klik otwiera menu kształtu, przeciąganie zmienia częstotliwość i głębokość. Ctrl lub kółko zmienia Q, Ctrl+kółko zmienia fokus, Alt+przeciąganie włącza odsłuch, ramką zaznaczasz kilka węzłów, dwuklik na węźle włącza lub omija pasmo |
| Stopka | **BYPASS** (miękki), **DELTA** (słyszysz tylko to, co usuwane), **MIX**, **WYJŚCIE**, **JAKOŚĆ** normalna, wysoka lub ultra plus **faza liniowa**, **NISKA LATENCJA**. Kłódki trzymają jakość i niską latencję przy zmianie presetu |
| Sidechain | Redukcja i krzywa liczone z sygnału klucza: przycisk **SC**, odsłuch sidechain i miernik |
| Wielokanałowo | Od mono do **9.1.6**. Zestawy LR, C, LFE, surround i sufit, każdy z włącz/omiń, odsłuchem, deltą i własną głębokością. **Link wszystkich** oraz link w grupie. Pasma można przypisać do zestawu kanałów. Mierniki maks. redukcji na kanał: klik omija parę, Ctrl+klik jeden kanał, a najechanie pokazuje parę na wykresie |
| Presety | **85 presetów** w 11 kategoriach. Wyszukiwarka, filtry (wszystkie, fabryczne, użytkownika, ulubione), podgląd krzywej, opis ze wskazówkami, zapisz i zapisz jako, edycja informacji, ulubione oraz **preset domyślny** (pinezka) |
| AI | **Asystent AI** dla wokalu i instrumentów. Słucha nagrania (ok. 6 s), symuluje silnik na tym fragmencie, znajduje rezonanse i dobiera tryb, głębokość (kalibrowaną do docelowej redukcji), szczegóły, czasy, pochylenia, stereo i pasma krzywej. Na koniec wyjaśnia wybór po polsku i pokazuje wykres przed i po. Ma 15 źródeł, 6 celów i przycisk **Cofnij AI** |
| Interfejs | Rozmiary 80–200%, przeciąganie rogu okna, pełny ekran i GPU. Do tego cofnij/ponów, A/B z kopiowaniem, MIDI Learn (prawy klik), wpisywanie wartości (np. `6k3` lub `6,3k`) i podpowiedzi po polsku |
| Ustawienia (zębatka) | Podpowiedzi, częstotliwość przy kursorze, **motyw wysokiego kontrastu**, klawisze B (bypass) i D (delta), nawigacja klawiszami, „zawsze renderuj w ultra”, niska latencja dla wszystkich instancji, odsłuch pasma przy przeciąganiu i odsłuch pasma z deltą |

## Presety (wybrane)
- **Wokal:** Szorstkość głosu, Wokal naturalny, Wokal pop - jasny, Wokal rap, Wokal - sybilanty, Piskliwy sybilant, Wokal - efekt zbliżeniowy, Wokal - muł, Chórki gęste, Lektor / podcast, Wokal - nagranie na żywo i inne.
- **Klawisze:** Balanser fortepianu, Fortepian jasny, Piano elektryczne, Organy, Pad - rezonanse, Syntezator lead ostry.
- **Perkusja:** Rezonanse talerzy, Wygładzacz bębnów, Werbel - dzwonienie, Tomy - rezonanse, Overheady, Stopa - pudełko, Hi-hat ostry i inne.
- **Gitara:** Gitara akustyczna de-boom, Ostra gitara elektryczna, Czterościeżkowy metalowy GTR, Gitara - fizz przesteru i inne.
- **Orkiestra:** Skrzypce, Wiolonczela, Sekcja smyczkowa, Dęte blaszane, Flet - syczenie, Chór klasyczny, Orkiestra - całość.
- **Bas:** Oswoić kontrabas, Muł z basu elektrycznego, Bas - de-honk, Rezonansowa kolumna basowa, Bas syntezatorowy 808 i inne.
- **Sidechain:** Zrób miejsce dla głównego wokalu, Bass Ducker, Przesłuch hi-hatu w werblu, Miejsce dla stopy, Miejsce dla dialogu i inne.
- Do tego kategorie **Mastering**, **Mixbus**, **Sound design** i **Różne** (Domyślny fabryczny, Pasmowy, Ekstraktor detali, Płaski start…).

## Kompilacja przez GitHub (jak poprzednie wtyczki Mateo)

1. Utwórz repozytorium na GitHubie i wgraj **całą zawartość** tego folderu, razem z ukrytym folderem `.github`.
2. Workflow *Build Mateo GFiltr Pro (Windows VST3)* uruchomi się automatycznie w zakładce **Actions**.
3. Pobierz artefakt **Mateo-GFiltr-Pro-Windows-VST3**. W środku są:
   - `Mateo GFiltr Pro.vst3`: skopiuj do `C:\Program Files\Common Files\VST3\`,
   - wersja Standalone `Mateo GFiltr Pro.exe`,
   - instalator `Mateo-GFiltr-Pro-Setup.exe`.

## Szybki start
1. Wczytaj **Domyślny fabryczny** i podkręcaj **GŁĘBOKOŚĆ**, aż usłyszysz zbyt mocne tłumienie, potem lekko cofnij.
2. **SZCZEGÓŁY**: mniej, by wyrównać ogólne narastanie energii; więcej, by celować w konkretne rezonanse.
3. Włącz **DELTA**, aby słyszeć tylko to, co jest usuwane.
4. Węzłami na wykresie skup przetwarzanie: podbijaj obszar, aż usłyszysz rezonanse, które chcesz usunąć.
5. Wyłącz DELTA, dopasuj głębokość i porównaj z **BYPASS**.

Albo kliknij **AI**, wybierz źródło (np. Wokal) i cel (np. Szorstkość), kliknij **SŁUCHAJ I DOBIERZ** i odtwórz nagranie.

**Sidechain:** w DAW skieruj sygnał klucza na wejście sidechain wtyczki i włącz **SC**. Przykład: wokal prowadzący jako klucz dla szyny akompaniamentu.

## Latencja

| Tryb | 44,1/48 kHz | 88,2/96 kHz | 176,4/192 kHz |
|---|---|---|---|
| Normalna / wysoka / ultra (faza minimalna) | 2048 | 4096 | 8192 |
| Faza liniowa | 3072 | 6144 | 12288 |
| Niska latencja | 0 | 0 | 0 |

Wtyczka zgłasza latencję do DAW automatycznie.

## Uwagi
- **Algorytm, nazwy i grafika są własne Mateo.** Funkcje są wzorowane na Soothe3, ale to nie jest kopia kodu ani wyglądu oeksound.
- Silnik: analiza widmowa na ramkach, detekcja rezonansów względem lokalnej linii bazowej (tryb łagodny) albo progu bezwzględnego (tryb twardy). Wygładzanie w czasie i w częstotliwości. Filtr dynamiczny o fazie minimalnej (cepstrum) lub liniowej. Tryb niskiej latencji używa filtra FIR bez opóźnienia.
- **Pro Tools / AAX:** wtyczka jest w formacie VST3. Pro Tools wymaga formatu AAX, którego tu nie ma.
- **CPU** (stereo 48 kHz, maszyna testowa 2,3 GHz):
  - normalna: ok. 3,5%,
  - wysoka: ok. 7%,
  - ultra: ok. 18%,
  - faza liniowa: ok. 2,5%,
  - niska latencja: ok. 7,5%,
  - 9.1.6 w jakości normalnej: ok. 30%.

  Ciche kanały praktycznie nie obciążają procesora. Na typowym komputerze obciążenie jest 2–3 razy mniejsze.
- Presety użytkownika: `Dokumenty\Mateo\Mateo GFiltr Pro\Presets` (`.mgfpreset`). Ulubione i preset domyślny: `presets_meta.xml`.

## Testy (wykonane przy budowie)
- **Głębokość 0:** wyjście jest identyczne z wejściem (błąd −136 dB).
- **Mix 0%:** wyjście jest identyczne z wejściem.
- **Delta:** suma wet + delta daje dokładnie sygnał suchy (−154 dB).
- **Sztuczny rezonans +14 dB przy 2,5 kHz:**
  - głębokość 5: −5,3 dB w paśmie rezonansu, a sąsiednie pasma tylko ok. −0,5 dB,
  - głębokość 10: −10 dB,
  - głębokość 20: −18 dB.
- **Szczegóły 0 → 10:** cięcia są coraz węższe i głębsze.
- **Maks. cięcie 2 dB:** redukcja wynosi dokładnie −2,0 dB.
- **Krzywa:** pasmo „wycięcie” wyłącza przetwarzanie w swoim obszarze, a dzwon +10 je wzmacnia.
- **Sidechain:** rezonans obecny tylko w kluczu jest wycinany z czystego sygnału.
- **Tryby:** faza liniowa i niska latencja dają taką samą redukcję jak tryb domyślny. Tryb twardy zależy od poziomu.
- **Formaty i stabilność:**
  - mono, stereo, 5.1, 7.1.4 i 9.1.6 działają, a stereo→mono jest odrzucane,
  - 85 presetów przetworzonych bez NaN,
  - zapis i odczyt stanu są zgodne.
- **AI:** wykrywa ukryty rezonans toru nagraniowego (3,2 kHz) w ok. 1,3 s i kalibruje głębokość do docelowej redukcji.
