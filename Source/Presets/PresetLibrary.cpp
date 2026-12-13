#include "PresetLibrary.h"

namespace mgf
{
    namespace
    {
        // budowniczy presetu fabrycznego
        struct FP
        {
            Preset p;
            int nb = 0;
            FP (const char* name, const char* cat)
            {
                p.name = PL (name);
                p.category = PL (cat);
                p.values = defaultValues();
                for (int b = 0; b < kNumBands; ++b) p.values[(size_t) bp (b, bUsed)] = 0;
            }
            FP& set (int i, float v)       { p.values[(size_t) i] = v; return *this; }
            FP& mode (int m)               { return set (pMode, (float) m); }
            FP& depth (float d)            { return set (pDepth, d); }
            FP& detail (float d)           { return set (pDetail, d); }
            FP& att (float a)              { return set (pAttack, a); }
            FP& rel (float r)              { return set (pRelease, r); }
            FP& ms (float lnk = 100)       { set (pStereoMode, 1); return set (pLink, lnk); }
            FP& link (float l)             { return set (pLink, l); }
            FP& focus (float f)            { return set (pFocus, f); }
            FP& tiltDet (float lo, float hi) { set (pTiltDetLo, lo); return set (pTiltDetHi, hi); }
            FP& tiltAtt (float lo, float hi) { set (pTiltAttLo, lo); return set (pTiltAttHi, hi); }
            FP& tiltRel (float lo, float hi) { set (pTiltRelLo, lo); return set (pTiltRelHi, hi); }
            FP& maxcut (float c)           { return set (pMaxCut, c); }
            FP& trim (float t)             { return set (pWetTrim, t); }
            FP& mix (float m)              { return set (pMix, m); }
            FP& sc()                       { return set (pScOn, 1); }
            FP& lowLat()                   { return set (pLowLat, 1); }
            FP& band (int shape, float f, float d, float q, int slope = 1, float foc = 0)
            {
                if (nb >= kNumBands) return *this;
                const int b = nb++;
                set (bp (b, bUsed), 1); set (bp (b, bOn), 1); set (bp (b, bShape), (float) shape);
                set (bp (b, bFreq), f); set (bp (b, bDepth), d); set (bp (b, bQ), q); set (bp (b, bSlope), (float) slope);
                return set (bp (b, bFocus), foc);
            }
            FP& lc (float f, int slope = 1)                 { return band (shLowCut, f, 0, 0.7f, slope); }
            FP& hc (float f, int slope = 1)                 { return band (shHighCut, f, 0, 0.7f, slope); }
            FP& bell (float f, float d, float q = 1.0f)     { return band (shBell, f, d, q); }
            FP& ls (float f, float d, float q = 0.7f)       { return band (shLowShelf, f, d, q); }
            FP& hs (float f, float d, float q = 0.7f)       { return band (shHighShelf, f, d, q); }
            FP& bpass (float f, float d, float q = 0.8f)    { return band (shBandpass, f, d, q); }
            FP& rej (float f, float q = 1.5f)               { return band (shReject, f, 0, q); }
            FP& tilt (float f, float d)                     { return band (shTilt, f, d, 0.7f); }
            FP& desc (const char* d)                        { p.description = PL (d); return *this; }
        };
    }

    juce::StringArray PresetLibrary::categories()
    {
        return { PL ("Różne"), PL ("Bas"), PL ("Perkusja"), PL ("Gitara"), PL ("Klawisze"), PL ("Orkiestra"),
                 PL ("Wokal"), PL ("Mastering"), PL ("Mixbus"), PL ("Sidechain"), PL ("Sound design") };
    }

    juce::String PresetLibrary::categoryTag (const juce::String& c)
    {
        const auto cats = categories();
        static const char* tags[] = { "misc", "bas", "perk", "gitara", "klaw", "orkiestra", "wokal", "master", "mixbus", "sc", "design" };
        const int i = cats.indexOf (c);
        return i >= 0 ? juce::String (tags[i]) : c.toLowerCase();
    }

    PresetLibrary::PresetLibrary()
    {
        buildFactory();
        loadMeta();
        rescanUser();
    }

    void PresetLibrary::buildFactory()
    {
        std::vector<FP> f;
        auto add = [&f] (FP p) { f.push_back (std::move (p)); };

        // ---------------- Różne ----------------
        add (FP ("Domyślny fabryczny", "Różne").lc (100).bell (4000, 3, 0.7f).hc (16000)
             .desc ("Uniwersalny start: podkręcaj głębokość, aż usłyszysz zbyt mocne tłumienie, potem lekko cofnij. Włącz DELTA, by usłyszeć, co jest usuwane."));
        add (FP ("Płaski start", "Różne").desc ("Bez pasm krzywej - czysty punkt wyjścia do własnych ustawień."));
        add (FP ("Pasmowy", "Różne").bpass (3000, 0, 0.8f).depth (6)
             .desc ("Przetwarza tylko obszar węzła pasmowego. Przesuń go na problem; dwuklik dodaje kolejne pasma (działają równolegle)."));
        add (FP ("Ekstraktor detali", "Różne").depth (14).detail (9).att (1).rel (1)
             .desc ("Bardzo mocne, wąskie cięcia. Włącz DELTA, by wydobyć same rezonanse - przydatne do analizy i jako efekt."));
        add (FP ("Delikatne wygładzenie", "Różne").depth (3).detail (4).rel (4).lc (60)
             .desc ("Subtelna praca na każdym śladzie. Ok. 1-2 dB redukcji."));
        add (FP ("Chirurgiczny", "Różne").depth (7).detail (9).att (3).rel (2.5f).lc (80)
             .desc ("Wąskie, głębokie wcięcia tylko tam, gdzie rezonanse wyraźnie wystają."));
        add (FP ("Szerokie wyrównanie", "Różne").depth (6).detail (1.5f).att (6).rel (6)
             .desc ("Niski poziom szczegółów: wyrównuje ogólne narastanie energii zamiast pojedynczych pików."));
        add (FP ("Tylko góra", "Różne").lc (2000, 3).depth (6).detail (6)
             .desc ("Przetwarza tylko pasmo powyżej ok. 2 kHz."));
        add (FP ("Tylko dół i środek", "Różne").hc (1000, 3).depth (5).detail (4)
             .desc ("Przetwarza tylko pasmo poniżej ok. 1 kHz."));
        add (FP ("Nagrywanie - zero latencji", "Różne").lowLat().depth (5).lc (90).bell (3500, 2, 0.8f)
             .desc ("Tryb niskiej latencji: 0 próbek opóźnienia - do odsłuchu podczas nagrywania."));

        // ---------------- Wokal ----------------
        add (FP ("Szorstkość głosu", "Wokal").depth (6).detail (6).att (4).rel (3).tiltDet (-30, 30).lc (90).bell (3200, 4, 1.2f).bell (5500, 2, 1.5f)
             .desc ("Wysoce spersonalizowane ustawienie dla specyficznych rezonansów toru nagraniowego. Sekcja pochylenia przesuwa szczegóły i czasy z częstotliwością: niższa szczegółowość w dole dla ogólnego wyrównania, wyższa dla rezonansów w górze."));
        add (FP ("Wokal naturalny", "Wokal").depth (4.5f).detail (5).att (4.5f).rel (3).lc (90).bell (2800, 2, 0.8f)
             .desc ("Przezroczyste wygładzenie wokalu bez utraty charakteru. Ok. 2-3 dB redukcji."));
        add (FP ("Wokal pop - jasny", "Wokal").depth (6).detail (6.5f).att (3.5f).rel (2.5f).tiltDet (-20, 40).lc (120).bell (3500, 3, 1).bell (8000, 2, 1)
             .desc ("Dla jasnych, mocno skompresowanych wokali popowych - kontroluje ostrość 3-8 kHz."));
        add (FP ("Wokal rap", "Wokal").depth (6).detail (5.5f).att (3).rel (2.5f).lc (100).bell (2500, 3, 1).bell (6000, 2, 1.2f)
             .desc ("Szybka reakcja na zmienne rezonanse mowy rytmicznej."));
        add (FP ("Wokal - sybilanty", "Wokal").depth (7).detail (7).att (1.5f).rel (2).lc (3500, 3).bell (7000, 5, 1.0f)
             .desc ("Umiarkowany de-esser: działa tylko powyżej ok. 3,5 kHz. Dostosuj częstotliwość węzła do sybilantów."));
        add (FP ("Piskliwy sybilant", "Wokal").depth (9).detail (8).att (1).rel (1.8f).lc (5000, 3).bell (8500, 6, 1.2f)
             .desc ("Mocniej na ostre, przenikliwe 's' i 'sz' w okolicy 7-10 kHz."));
        add (FP ("Wokal - efekt zbliżeniowy", "Wokal").depth (6).detail (3).att (6).rel (5).hc (1200, 3).bell (220, 3, 0.9f)
             .desc ("Wyrównuje nadmiar dołu przy śpiewaniu blisko mikrofonu - pracuje tylko poniżej ok. 1 kHz."));
        add (FP ("Wokal - muł", "Wokal").depth (5).detail (4).att (5).rel (4).lc (100).bell (350, 4, 1).hc (3000, 2)
             .desc ("Czyści zamulony dolny środek (200-500 Hz)."));
        add (FP ("Wokal rockowy", "Wokal").depth (6.5f).detail (5.5f).att (3.5f).rel (3).lc (120).bell (2200, 3, 1).bell (4500, 3, 1.2f)
             .desc ("Ujarzmia agresywne rezonanse głośnego, przesterowanego śpiewu."));
        add (FP ("Chórki gęste", "Wokal").depth (7).detail (4).att (5).rel (4).lc (150).bell (3000, 2, 0.7f)
             .desc ("Spłaszcza narastające rezonanse wielu nakładanych głosów, by chórki usiadły za wokalem."));
        add (FP ("Lektor / podcast", "Wokal").depth (5).detail (5).att (4).rel (3.5f).lc (80).bell (250, 2, 1).bell (3000, 2, 1)
             .desc ("Mowa: usuwa dudnienie pomieszczenia i nosową ostrość."));
        add (FP ("Wokal - oddechy i szept", "Wokal").depth (5).detail (6).att (3).rel (3).lc (2500, 2).hs (6000, 3)
             .desc ("Wygładza syczące oddechy i szepty w górze pasma."));
        add (FP ("Wokal klasyczny", "Wokal").depth (3.5f).detail (6.5f).att (5).rel (4).lc (80).bell (3000, 2, 1.5f)
             .desc ("Delikatnie, z zachowaniem naturalnej barwy i formantów śpiewu klasycznego."));
        add (FP ("Wokal - nagranie na żywo", "Wokal").lowLat().depth (5).detail (5).att (4).rel (3).lc (100).bell (3000, 2, 1)
             .desc ("Niska latencja do odsłuchu podczas nagrywania - wykonawca słyszy wygładzony głos od pierwszego ujęcia."));

        // ---------------- Bas ----------------
        add (FP ("Oswoić kontrabas", "Bas").depth (5.5f).detail (4.5f).att (6).rel (4.5f).tiltAtt (40, 0).lc (35).bell (120, 3, 1.2f).bell (280, 2, 1)
             .desc ("Ujarzmia dudniące, nierówne nuty kontrabasu bez utraty drewna i ataku."));
        add (FP ("Muł z basu elektrycznego", "Bas").depth (5).detail (4).att (5).rel (4).lc (40).bell (250, 4, 1).hc (1500, 2)
             .desc ("Usuwa muł z basu elektrycznego. Ustaw głębokość na ok. 3 dB redukcji, w razie potrzeby mocniej."));
        add (FP ("Bas - de-honk", "Bas").depth (6).detail (5).att (5).rel (4).lc (200, 2).bell (750, 4, 1.2f).hc (2500, 2)
             .desc ("Wycisza nosowy 'honk' basu w okolicy 600-900 Hz."));
        add (FP ("Rezonansowa kolumna basowa", "Bas").depth (6).detail (6).att (6).rel (5).lc (40).bell (160, 3, 1.5f).bell (420, 2, 1.5f)
             .desc ("Dla basu z mikrofonu przy kolumnie: wyrównuje rezonanse obudowy."));
        add (FP ("Równy dół", "Bas").depth (5).detail (3.5f).att (6.5f).rel (5).tiltAtt (50, 0).hc (400, 2)
             .desc ("Wyrównuje głośność kolejnych nut w dole pasma."));
        add (FP ("Bas syntezatorowy 808", "Bas").depth (4.5f).detail (5).att (7).rel (4).tiltRel (-40, 0).hc (300, 2).bell (80, 2, 1)
             .desc ("Kontroluje buczące nuty 808, z szybszym zwolnieniem w dole, by bas był bardziej do przodu."));
        add (FP ("Bas - klarowność", "Bas").depth (5).detail (5).att (6).rel (3.5f).lc (150, 2).bell (1200, 2, 1).hc (5000, 2)
             .desc ("Czyści środek basu, by palce i atak były lepiej słyszalne."));

        // ---------------- Perkusja ----------------
        add (FP ("Rezonanse talerzy", "Perkusja").depth (6.5f).detail (7.5f).att (3.5f).rel (2.5f).tiltDet (0, 40).lc (2500, 2).bell (6000, 3, 0.8f)
             .desc ("Wygładza metaliczne, dzwoniące rezonanse talerzy w górze pasma."));
        add (FP ("Wygładzacz bębnów", "Perkusja").depth (5).detail (4.5f).att (6.5f).rel (3).tiltAtt (60, 0).tiltDet (-20, 30).ms (100)
             .desc ("Wygładza szynę perkusji, przepuszczając transjenty (wolniejszy atak w dole). Ok. 3 dB redukcji."));
        add (FP ("Werbel - dzwonienie", "Perkusja").depth (7).detail (8).att (4).rel (2).lc (150).bell (900, 3, 1.5f).hc (6000, 2)
             .desc ("Tłumi dzwoniący ton membrany werbla bez dotykania uderzenia."));
        add (FP ("Tomy - rezonanse", "Perkusja").depth (6).detail (7).att (5).rel (2.5f).lc (60).bell (180, 2, 1.2f).bell (500, 2, 1.2f).hc (5000, 2)
             .desc ("Skraca długie, rezonujące wybrzmienia tomów."));
        add (FP ("Overheady - rezonanse", "Perkusja").depth (5.5f).detail (7).att (4).rel (2.5f).ms (100).lc (250).bell (4000, 2, 0.8f)
             .desc ("Ostre, rezonansowe overheady. Wysoka szczegółowość pomaga przy ostrym materiale."));
        add (FP ("Stopa - pudełko", "Perkusja").depth (6).detail (5).att (6).rel (3).lc (150, 2).bell (380, 4, 1.2f).hc (2000, 2)
             .desc ("Usuwa 'pudełkowy' środek stopy (300-500 Hz)."));
        add (FP ("Room perkusji", "Perkusja").depth (6).detail (4).att (5).rel (5).ms (100).lc (100).bell (500, 2, 0.8f).bell (2500, 2, 0.8f)
             .desc ("Wyrównuje rezonanse pomieszczenia w mikrofonach ambientowych."));
        add (FP ("Hi-hat ostry", "Perkusja").depth (6).detail (7).att (2.5f).rel (2).lc (4000, 3).bell (9000, 3, 1)
             .desc ("Łagodzi kłujące uderzenia hi-hatu."));
        add (FP ("Szyna perkusji - klej", "Perkusja").depth (3.5f).detail (3).att (7).rel (4).ms (100).tiltAtt (60, 20)
             .desc ("Subtelne zszycie całego zestawu. Duży atak zachowuje punch."));

        // ---------------- Gitara ----------------
        add (FP ("Gitara akustyczna de-boom", "Gitara").depth (6).detail (4).att (5.5f).rel (4).tiltAtt (40, 0).hc (900, 2).bell (180, 4, 1.2f)
             .desc ("Usuwa dudnienie pudła rezonansowego - przetwarzanie tylko w dole pasma."));
        add (FP ("Ostra gitara elektryczna", "Gitara").depth (6.5f).detail (6).att (4).rel (3).lc (1200, 2).bell (3000, 4, 1).bell (5500, 2, 1.2f)
             .desc ("Ujarzmia ostrość i kłujące rezonanse przesterowanej gitary w 2-6 kHz."));
        add (FP ("Czterościeżkowy metalowy GTR", "Gitara").depth (7).detail (5).att (4).rel (3).ms (100).lc (100).bell (2500, 3, 0.9f).bell (4500, 3, 1.2f).bell (300, 2, 1)
             .desc ("Dla poczwórnie nagranych gitar metalowych: zbiera narastające rezonanse wielu ścieżek w ścianę dźwięku."));
        add (FP ("Gitara akustyczna - struny", "Gitara").depth (5.5f).detail (7).att (3.5f).rel (2.5f).lc (2500, 2).bell (5000, 3, 1)
             .desc ("Łagodzi piskliwe, metaliczne struny i szum palców."));
        add (FP ("Gitara elektryczna czysta", "Gitara").depth (4.5f).detail (5.5f).att (4.5f).rel (3).lc (80).bell (2000, 2, 1)
             .desc ("Delikatne wyrównanie czystej gitary."));
        add (FP ("Gitara - fizz przesteru", "Gitara").depth (6).detail (5.5f).att (3).rel (2.5f).lc (4000, 3).hs (7000, 3)
             .desc ("Usuwa 'brzęczący' fizz przesteru powyżej 5 kHz."));
        add (FP ("Gitara - rezonanse kolumny", "Gitara").depth (6).detail (7).att (5).rel (3).lc (80).bell (1800, 3, 1.5f).bell (3600, 2, 1.5f)
             .desc ("Dla mikrofonu przy głośniku: wąskie rezonanse kolumny i pomieszczenia."));
        add (FP ("Gitara klasyczna", "Gitara").depth (4.5f).detail (5).att (5.5f).rel (3.5f).lc (70).bell (200, 2, 1).bell (2500, 1.5f, 1)
             .desc ("Naturalnie: lekko dół pudła i ostrość szarpnięcia."));

        // ---------------- Klawisze ----------------
        add (FP ("Balanser fortepianu", "Klawisze").depth (5).detail (5).att (6).rel (4).tiltDet (-20, 20).tiltAtt (30, 0).lc (40).bell (300, 2, 0.8f).bell (3000, 2, 0.8f)
             .desc ("Wyrównuje nierówne nuty i rezonanse pudła fortepianu w całym zakresie."));
        add (FP ("Fortepian jasny", "Klawisze").depth (5.5f).detail (6).att (5).rel (3).lc (500, 2).bell (3500, 3, 1)
             .desc ("Kontroluje ostrą górę jasnego fortepianu popowego."));
        add (FP ("Piano elektryczne", "Klawisze").depth (5).detail (6).att (5).rel (3.5f).lc (80).bell (1200, 2, 1.2f).bell (2600, 2, 1.2f)
             .desc ("Dzwoniące rezonanse pianina elektrycznego."));
        add (FP ("Organy", "Klawisze").depth (5).detail (4.5f).att (5).rel (4).lc (60).bell (800, 2, 0.8f)
             .desc ("Wyrównuje pojedyncze, za głośne alikwoty organów."));
        add (FP ("Pad - rezonanse", "Klawisze").depth (6).detail (6).att (6).rel (5).ms (100).lc (150).bell (2000, 2, 0.7f)
             .desc ("Rezonansowe pady syntezatorowe z filtrem o wysokiej rezonansowości."));
        add (FP ("Syntezator lead ostry", "Klawisze").depth (7).detail (6).att (2.5f).rel (2).lc (800, 2).bell (3500, 4, 1)
             .desc ("Ujarzmia przenikliwe leady."));

        // ---------------- Orkiestra ----------------
        add (FP ("Skrzypce", "Orkiestra").depth (5.5f).detail (6).att (4.5f).rel (3.5f).tiltDet (0, 30).lc (180).bell (2800, 3, 1.2f).bell (5500, 2, 1.2f)
             .desc ("Łagodzi ostre, piszczące rezonanse skrzypiec bez utraty smyczka."));
        add (FP ("Wiolonczela", "Orkiestra").depth (5).detail (5).att (5).rel (4).lc (60).bell (250, 2, 1).bell (2000, 2, 1)
             .desc ("Wyrównuje wilcze tony i dudniące nuty wiolonczeli."));
        add (FP ("Sekcja smyczkowa", "Orkiestra").depth (5).detail (4.5f).att (5.5f).rel (4.5f).ms (100).lc (80).bell (3000, 2, 0.8f)
             .desc ("Szeroka kontrola narastania energii całej sekcji."));
        add (FP ("Dęte blaszane", "Orkiestra").depth (6).detail (5.5f).att (4).rel (3).lc (100).bell (1500, 3, 1).bell (3500, 2, 1)
             .desc ("Usuwa twardą, blaszaną ostrość trąbek i puzonów."));
        add (FP ("Flet - syczenie", "Orkiestra").depth (5).detail (6).att (3).rel (2.5f).lc (3000, 2).bell (7000, 3, 1)
             .desc ("Łagodzi szum powietrza i syczące artefakty fletu."));
        add (FP ("Chór klasyczny", "Orkiestra").depth (5).detail (4.5f).att (5).rel (4).ms (100).lc (120).bell (2500, 2, 0.8f)
             .desc ("Wyrównuje rezonanse wielu głosów i akustyki sali."));
        add (FP ("Orkiestra - całość", "Orkiestra").depth (3.5f).detail (3.5f).att (6).rel (5).ms (100).maxcut (4)
             .desc ("Subtelne zszycie całej orkiestry, z limitem 4 dB."));

        // ---------------- Mastering ----------------
        add (FP ("Mastering - delikatnie", "Mastering").depth (2.5f).detail (3).att (6.5f).rel (5).ms (100).maxcut (3).tiltDet (-30, 0)
             .desc ("Bardzo subtelnie na sumie. Limit 3 dB pilnuje, by nic nie przesadziło."));
        add (FP ("Mastering - ostra góra", "Mastering").depth (4).detail (5).att (5).rel (4).ms (100).lc (2500, 2).maxcut (4)
             .desc ("Wygładza ostrość miksu tylko w górze pasma."));
        add (FP ("Mastering - nadmiar dołu-środka", "Mastering").depth (3.5f).detail (3).att (6).rel (5).ms (100).hc (800, 2).bell (300, 2, 0.8f).maxcut (3)
             .desc ("Zbiera narastanie 200-500 Hz w gęstych miksach."));
        add (FP ("Mastering M/S - boki", "Mastering").depth (4).detail (4).att (6).rel (5).ms (40).focus (80).lc (300, 2).maxcut (4)
             .desc ("Fokus na kanale bocznym: czyści rezonanse szerokiej części obrazu."));
        add (FP ("Mastering - szeroki wygładzacz", "Mastering").depth (3).detail (1.5f).att (7).rel (6).ms (100).maxcut (2.5f)
             .desc ("Niska szczegółowość: wyrównuje balans tonalny zamiast pojedynczych pików."));
        add (FP ("Mastering - limit 2 dB", "Mastering").depth (6).detail (5).att (5).rel (4).ms (100).maxcut (2)
             .desc ("Mocniejsza głębokość, ale maksymalna redukcja nie przekroczy 2 dB."));

        // ---------------- Mixbus ----------------
        add (FP ("Mixbus - klej", "Mixbus").depth (3).detail (3).att (6.5f).rel (5).ms (100).maxcut (3)
             .desc ("Subtelne zszycie miksu."));
        add (FP ("Mixbus - wyrównanie energii", "Mixbus").depth (4.5f).detail (2.5f).att (6).rel (5).ms (100).lc (80)
             .desc ("Wyrównuje narastanie częstotliwości z wielu śladów."));
        add (FP ("Szyna wokali", "Mixbus").depth (5).detail (5).att (4.5f).rel (3.5f).lc (120).bell (3000, 2, 0.8f).bell (7000, 2, 1)
             .desc ("Wspólna obróbka wszystkich wokali w szynie."));
        add (FP ("Szyna gitar", "Mixbus").depth (5).detail (5).att (4.5f).rel (3).ms (100).lc (100).bell (2500, 2, 0.9f)
             .desc ("Zbiera rezonanse kilku gitar w szynie."));
        add (FP ("Szyna syntezatorów", "Mixbus").depth (5).detail (5.5f).att (5).rel (4).ms (100).lc (120).bell (2000, 2, 0.8f)
             .desc ("Kontroluje rezonansowe syntezatory w szynie."));
        add (FP ("Szyna pogłosu", "Mixbus").depth (6).detail (5).att (5).rel (5).ms (100).lc (200).bell (2500, 2, 0.8f)
             .desc ("Usuwa dzwoniące rezonanse pogłosu - przed pogłosem lub na szynie efektów."));

        // ---------------- Sidechain ----------------
        add (FP ("Zrób miejsce dla głównego wokalu", "Sidechain").sc().depth (6).detail (3.5f).att (3).rel (4).ms (100).focus (-40).lc (200).hc (8000, 2).bell (2500, 3, 0.8f)
             .desc ("Wstaw na szynę akompaniamentu, a wokal prowadzący skieruj na wejście sidechain - wtyczka robi mu miejsce tam, gdzie śpiewa. Fokus na środku stabilizuje wokal w obrazie stereo."));
        add (FP ("Bass Ducker", "Sidechain").sc().mode (1).depth (9).detail (3).att (0.5f).rel (2).hc (250, 2)
             .desc ("Wstaw na bas, a stopę skieruj na sidechain: bas ustępuje stopie tylko w tych częstotliwościach i tylko w chwili uderzenia."));
        add (FP ("Przesłuch hi-hatu w werblu", "Sidechain").sc().depth (8).detail (7).att (1).rel (1.5f).lc (3000, 3)
             .desc ("Wstaw na werbel, a ślad hi-hatu skieruj na sidechain - kontroluje przesłuch hi-hatu."));
        add (FP ("Miejsce dla stopy", "Sidechain").sc().depth (7).detail (3).att (1).rel (2.5f).hc (400, 2)
             .desc ("Na szynę muzyki, stopa na sidechain: czyści dół w momencie uderzenia."));
        add (FP ("Miejsce dla dialogu", "Sidechain").sc().depth (6).detail (3).att (3).rel (5).lc (150).hc (6000, 2).bell (2000, 2, 0.7f)
             .desc ("Muzyka i efekty pod dialogiem filmowym: dialog na sidechain."));
        add (FP ("Wokal w miksie - środek M/S", "Sidechain").sc().depth (6).detail (3.5f).att (3).rel (4).ms (100).focus (-80).lc (200).hc (7000, 2)
             .desc ("Jak 'miejsce dla wokalu', ale tylko w kanale środkowym - boki pozostają nietknięte."));

        // ---------------- Sound design ----------------
        add (FP ("Szum zamiast tonu", "Sound design").mode (1).depth (20).detail (10).att (0).rel (0.5f)
             .desc ("Usuwa wszystkie rezonanse - zostaje głównie szum i nieharmoniczne zniekształcenia."));
        add (FP ("Wydobycie rezonansów", "Sound design").depth (15).detail (9).att (0.5f).rel (1)
             .desc ("Włącz DELTA: słyszysz same wycinane rezonanse - metaliczny, dzwoniący efekt."));
        add (FP ("Metaliczny cień", "Sound design").mode (1).depth (14).detail (8).att (1).rel (2).mix (60)
             .desc ("Mocne przetwarzanie zmiksowane z sygnałem suchym - widmowy, metaliczny cień."));
        add (FP ("Pulsujące pasmo", "Sound design").depth (12).detail (6).att (0).rel (0).bpass (1500, 4, 1.2f)
             .desc ("Bardzo szybkie stałe czasowe - pulsujący, 'oddychający' efekt w paśmie węzła."));
        add (FP ("Wyjałowienie", "Sound design").mode (1).depth (18).detail (5).att (2).rel (3)
             .desc ("Twardy tryb przy dużej głębokości zasadniczo zmienia charakter sygnału."));
        add (FP ("Szeptany radiowy", "Sound design").depth (16).detail (7).att (1).rel (1.5f).lc (400, 3).hc (5000, 3)
             .desc ("Wąskie pasmo i brak rezonansów - szepczący, radiowy charakter."));

        for (auto& fp : f) presets.add (fp.p);
        numFactory = presets.size();
    }

    int PresetLibrary::indexOf (const juce::String& name) const
    {
        for (int i = 0; i < presets.size(); ++i) if (presets.getReference (i).name == name) return i;
        return -1;
    }

    Values PresetLibrary::valuesFor (int index, const Values& cur, bool lockQuality, bool lockLowLat) const
    {
        Values v = presets.getReference (index).values;
        for (int i : { (int) pBypass, (int) pDelta, (int) pScListen }) v[(size_t) i] = cur[(size_t) i];
        for (int s = 0; s < kNumSets; ++s) { v[(size_t) mp (s, mListen)] = cur[(size_t) mp (s, mListen)]; v[(size_t) mp (s, mDelta)] = cur[(size_t) mp (s, mDelta)]; }
        if (lockQuality) { v[(size_t) pQuality] = cur[(size_t) pQuality]; v[(size_t) pLinear] = cur[(size_t) pLinear]; }
        if (lockLowLat) v[(size_t) pLowLat] = cur[(size_t) pLowLat];
        return v;
    }

    // ---- presety użytkownika -------------------------------------------------------------------------
    juce::File PresetLibrary::userFolder() const
    {
        return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Mateo").getChildFile ("Mateo GFiltr Pro").getChildFile ("Presets");
    }

    bool PresetLibrary::readPresetFile (const juce::File& f, Preset& out)
    {
        auto xml = juce::XmlDocument::parse (f);
        if (xml == nullptr || ! xml->hasTagName ("MateoGFiltrPreset")) return false;
        out.name = xml->getStringAttribute ("name", f.getFileNameWithoutExtension());
        out.category = xml->getStringAttribute ("category", PL ("Różne"));
        out.description = xml->getStringAttribute ("description");
        out.factory = false;
        out.file = f;
        std::map<juce::String, float> m;
        for (auto* e : xml->getChildWithTagNameIterator ("PARAM")) m[e->getStringAttribute ("id")] = (float) e->getDoubleAttribute ("value");
        out.values = defaultValues();
        for (int b = 0; b < kNumBands; ++b) out.values[(size_t) bp (b, bUsed)] = 0;
        mapToValues (m, out.values);
        return true;
    }

    void PresetLibrary::rescanUser()
    {
        presets.removeRange (numFactory, presets.size() - numFactory);
        const auto dir = userFolder();
        if (! dir.isDirectory()) return;
        auto files = dir.findChildFiles (juce::File::findFiles, true, "*.mgfpreset");
        files.sort();
        for (const auto& f : files)
        {
            Preset p;
            if (readPresetFile (f, p)) presets.add (p);
        }
    }

    juce::File PresetLibrary::saveUser (const juce::String& name, const juce::String& category, const juce::String& description, const Values& v)
    {
        const auto dir = userFolder();
        dir.createDirectory();
        const auto file = dir.getChildFile (juce::File::createLegalFileName (name) + ".mgfpreset");
        juce::XmlElement xml ("MateoGFiltrPreset");
        xml.setAttribute ("name", name);
        xml.setAttribute ("category", category);
        xml.setAttribute ("description", description);
        xml.setAttribute ("version", 1);
        for (const auto& [id, val] : valuesToMap (v))
        {
            auto* e = xml.createNewChildElement ("PARAM");
            e->setAttribute ("id", id);
            e->setAttribute ("value", (double) val);
        }
        xml.writeTo (file);
        rescanUser();
        return file;
    }

    bool PresetLibrary::deleteUser (int index)
    {
        if (! juce::isPositiveAndBelow (index, presets.size()) || presets.getReference (index).factory) return false;
        const bool ok = presets.getReference (index).file.deleteFile();
        rescanUser();
        return ok;
    }

    bool PresetLibrary::updateInfo (int index, const juce::String& newCategory)
    {
        if (! juce::isPositiveAndBelow (index, presets.size()) || presets.getReference (index).factory) return false;
        auto p = presets.getReference (index);
        saveUser (p.name, newCategory, p.description, p.values);
        return true;
    }

    // ---- ulubione / domyślny -------------------------------------------------------------------------
    void PresetLibrary::loadMeta()
    {
        const auto f = userFolder().getParentDirectory().getChildFile ("presets_meta.xml");
        if (auto xml = juce::XmlDocument::parse (f))
        {
            defaultName = xml->getStringAttribute ("default");
            for (auto* e : xml->getChildWithTagNameIterator ("FAV")) favourites.addIfNotAlreadyThere (e->getStringAttribute ("name"));
        }
    }

    void PresetLibrary::saveMeta() const
    {
        const auto dir = userFolder().getParentDirectory();
        dir.createDirectory();
        juce::XmlElement xml ("MateoGFiltrMeta");
        xml.setAttribute ("default", defaultName);
        for (const auto& n : favourites) xml.createNewChildElement ("FAV")->setAttribute ("name", n);
        xml.writeTo (dir.getChildFile ("presets_meta.xml"));
    }

    void PresetLibrary::setFavourite (const juce::String& name, bool on)
    {
        if (on) favourites.addIfNotAlreadyThere (name); else favourites.removeString (name);
        saveMeta();
    }

    void PresetLibrary::setDefaultName (const juce::String& n)
    {
        defaultName = n;
        saveMeta();
    }
}
