# Multiple string tuner

# Pitch detection

The pitch detection uses the YIN algorithm (de Cheveigné & Kawahara, 2002). To
detect the pitch of multiple strings the signal is first filtered with a band
pass filter and then the pitch detection is run.

# TODO

- [ ] Add GUI to configure the notes
- [ ] Measure the accuracy of the algorithm
- [ ] Configure and build as an Android App
- [x] Switch to single string mode one only one string is played
- [x] Stop detection if silence (hold previous note)


# Build

For release

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Realese
cmake --build build
# Run
./build/poly_tuner
```

For debug

```sh
cmake -S . -B debug -DCMAKE_BUILD_TYPE=Debug
cmake --build debug
# Run
./debug/poly_tuner
```

The repo is created from SasLuca's [template](https://github.com/SasLuca/raylib-cmake-template)

# AI usage declaration

Google Gemini was used to review the code, debugging assistance and improving
performance.

Perplexity was used to assist with creating the multithreading pull.

# References

de Cheveigné, A., & Kawahara, H. (2002). YIN, a fundamental frequency estimator for speech and music. Journal of the Acoustical Society of America, 111(4), 1917–1930. https://doi.org/10.1121/1.1458024
