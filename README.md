# The Big Boy — Bleak Audio

4-stage stereo preamp plugin (AU + VST3) for Logic Pro, built with JUCE.

**Controls:** Input → Stage (I Clean, II Warm, III Crunch, IV Filth) → Auto Gain → Output → Mix, plus a stereo peak meter (IN/OUT), presets, A/B and oversampling (1x–8x).

The four stages are modelled on Bleak Audio's reference recordings (a raw guitar DI and a 1 kHz sine, each run through every stage). Each stage is a pre-filter → drive → asymmetric clipper (two clippers for III Crunch) → post-EQ chain, with values fitted to those recordings. They live in `Source/StageParams.h`.

## Building the Mac plugin with GitHub

1. Create a new repository on GitHub (private is fine), e.g. `the-big-boy`.
2. Upload everything in this folder, keeping the `.github` folder, either by dragging the files into the GitHub web page or with:
   ```
   git init && git add . && git commit -m "The Big Boy v1.0"
   git branch -M main
   git remote add origin https://github.com/<you>/the-big-boy.git
   git push -u origin main
   ```
3. Open the repo's **Actions** tab. The **Build Mac plugin** workflow starts by itself on every push to `main`, or you can run it from **Run workflow**. A build takes about 10–15 minutes, faster next time once JUCE is cached.
4. When it shows a green tick, open the run and download **TheBigBoy-mac** under *Artifacts*.
5. Unzip it and follow `INSTALL.txt`: copy `The Big Boy.component` to `~/Library/Audio/Plug-Ins/Components/`, clear quarantine, and rescan in Logic's Plug-in Manager.

The workflow also runs Apple's `auval` check on the AU, so a green build means Logic should load it.

## Project layout

```
CMakeLists.txt                  JUCE 8 project (downloads JUCE automatically)
.github/workflows/build-mac.yml GitHub Actions: universal AU + VST3, ad-hoc signed, zipped
Source/StageParams.h            the fitted stage models
Source/StageDSP.h               filters + clipper
Source/PluginProcessor.*        audio: stages, crossfade, oversampling, auto gain, mix, meters, A/B
Source/PluginEditor.*           the UI
Source/PresetManager.*          factory + user presets (~/Library/Audio/Presets/Bleak Audio/The Big Boy)
Resources/                      Barlow Condensed font (OFL licence), Bleak Audio logo
```
