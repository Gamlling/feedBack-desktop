# Rocksmith jako drugie wejście

Gałąź bazuje na GP-50 i GC7. Drugie wejście może pracować w 48 kHz, kiedy silnik używa 44,1 kHz. Sygnał jest przeliczany przed detekcją, a odsłuch trafia do wspólnego wyjścia.

## Weryfikacja

- Test konwersji w `tests/extra_input_resampler.cpp` obejmuje ciągłość między blokami, izolację kanałów i filtrację.
- Test w `tests/gp50_resampler.cpp` sprawdza istniejący tor GP-50.
- Do wykonania pozostaje build Windows x64 dla Electron 35 i próba na fizycznym zestawie. Sprawdź, czy GP-50 utrzymuje 32 próbki, oba panele reagują osobno i oba instrumenty słychać na wspólnych głośnikach.

Procedura kompilacji i przypięte zależności są w [notatkach GP-50](BUILD_GP50_TEST2.txt).
